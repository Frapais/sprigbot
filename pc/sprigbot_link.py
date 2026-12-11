#!/usr/bin/env python3
"""SprigLink - PC side.

Connects a SprigBot (running the SprigLink micro-ROS transport) to a micro-ROS
Agent running on this computer in "udp4" mode.

Why this exists: with normal micro-ROS WiFi the robot sends packets *to* the PC,
which needs the PC to accept incoming traffic (Windows Firewall rules, WSL port
forwarding, Hyper-V firewall changes). Here the PC always speaks first:

  * twice a second this program sends a small "hello" (with the robot's name) to
    the robot's UDP port;
  * the robot answers and sends its micro-ROS packets back to the address the
    hello came from;
  * this program forwards those packets, unchanged, to the local Agent and passes
    the Agent's replies back to the robot.

Every packet arriving from the robot is a reply to traffic this PC started, which
Windows, WSL's default NAT networking and its Hyper-V firewall all allow without
any configuration. Nothing on this PC is opened to the network.

Only the Python standard library is used.
"""
import argparse
import ipaddress
import os
import re
import select
import shutil
import socket
import subprocess
import sys
import time

MAGIC = b"SPRIGLNK"
HELLO_PERIOD_S = 0.5      # hello to the robot (also keeps the NAT/firewall flow alive)
SWEEP_PERIOD_S = 3.0      # how often to re-ask the whole network while searching
SILENT_AFTER_S = 3.0      # robot considered silent after this long without packets
RESEARCH_AFTER_S = 15.0   # silent this long -> search the network again (its address may have changed)
CACHE_DIR = os.path.expanduser("~/.sprigbot")


def log(msg):
    print(time.strftime("%H:%M:%S"), msg, flush=True)


def hello_packet(name):
    return MAGIC + b"H" + name.encode()


def is_answer(data, name):
    return data == MAGIC + b"A" + name.encode()


def is_ctrl(data):
    return len(data) >= 9 and data[:8] == MAGIC


# ------------------------------------------------------------------ discovery
def _powershell():
    for p in (shutil.which("powershell.exe"),
              "/mnt/c/Windows/System32/WindowsPowerShell/v1.0/powershell.exe"):
        if p and os.path.exists(p):
            return p
    return None


def windows_networks():
    """The Windows PC's own LAN networks (asked through WSL interop)."""
    ps = _powershell()
    if not ps:
        return []
    script = ("Get-NetIPConfiguration | Where-Object { $_.IPv4DefaultGateway -ne $null -and "
              "$_.NetAdapter.Status -eq 'Up' } | ForEach-Object { $_.IPv4Address | "
              "ForEach-Object { $_.IPAddress + '/' + $_.PrefixLength } }")
    try:
        out = subprocess.run([ps, "-NoProfile", "-NonInteractive", "-Command", script],
                             capture_output=True, text=True, timeout=30).stdout
    except (OSError, subprocess.SubprocessError):
        return []
    return [line.strip() for line in out.splitlines() if line.strip()]


def linux_networks():
    """This Linux system's own networks (used in WSL mirrored mode or on plain Linux)."""
    try:
        out = subprocess.run(["ip", "-4", "-o", "addr", "show"], capture_output=True,
                             text=True, timeout=10).stdout
    except (OSError, subprocess.SubprocessError):
        return []
    return re.findall(r"inet (\d+\.\d+\.\d+\.\d+/\d+)", out)


def sweep_targets():
    """Every address in the /24 around each of the PC's IPv4 addresses."""
    targets, seen = [], set()
    for text in windows_networks() + linux_networks():
        try:
            iface = ipaddress.ip_interface(text)
        except ValueError:
            continue
        ip = iface.ip
        if ip.is_loopback or ip.is_link_local or ip.is_multicast:
            continue
        net = ipaddress.ip_network(f"{ip}/24", strict=False)
        if net in seen:
            continue
        seen.add(net)
        targets.append((net, [str(h) for h in net.hosts() if h != ip]))
    return targets


def cache_path(name):
    return os.path.join(CACHE_DIR, f"{name}.ip")


def load_cached(name):
    try:
        with open(cache_path(name)) as f:
            return f.read().strip() or None
    except OSError:
        return None


def save_cached(name, ip):
    try:
        os.makedirs(CACHE_DIR, exist_ok=True)
        with open(cache_path(name), "w") as f:
            f.write(ip)
    except OSError:
        pass


# ------------------------------------------------------------------ main loop
def run(args):
    name = args.name
    if not re.fullmatch(r"[a-z0-9_]{1,31}", name):
        sys.exit("Robot name must be 1-31 lowercase letters, digits or underscores.")

    robot_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    robot_sock.bind(("0.0.0.0", 0))
    agent_sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    agent_sock.bind(("127.0.0.1", 0))
    agent_sock.connect(("127.0.0.1", args.agent_port))

    hello = hello_packet(name)
    robot = None                 # (ip, port) once known
    candidates = []              # addresses to try before sweeping
    if args.robot:
        try:
            candidates = [socket.gethostbyname(args.robot)]
        except OSError:
            sys.exit(f"Cannot resolve '{args.robot}'. Use the robot's IP address "
                     f"(shown in the Arduino Serial Monitor).")
    else:
        cached = load_cached(name)
        if cached:
            candidates = [cached]

    def send_robot(data, addr):
        try:
            robot_sock.sendto(data, addr)
        except OSError:
            pass                 # e.g. "no route to host" while the robot is off - keep trying

    nets, nets_time, nets_warned = None, 0.0, False
    last_hello = last_sweep = 0.0
    first_try_until = time.monotonic() + 2.0
    last_rx = 0.0
    silent_reported = False
    traffic_reported = False
    agent_warned = False
    rx_count = tx_count = 0

    if candidates:
        log(f"Looking for robot '{name}' at {candidates[0]} ...")
    else:
        log(f"Looking for robot '{name}' on your network ...")

    try:
        while True:
            now = time.monotonic()

            # ---- send hellos / search
            if robot and now - last_hello >= HELLO_PERIOD_S:
                send_robot(hello, robot)
                last_hello = now
            elif not robot:
                if candidates and now - last_hello >= HELLO_PERIOD_S:
                    for c in candidates:
                        send_robot(hello, (c, args.robot_port))
                    last_hello = now
                fixed_ip = bool(args.robot)
                if not fixed_ip and now >= first_try_until and now - last_sweep >= SWEEP_PERIOD_S:
                    if nets is None or now - nets_time > 60:
                        nets, nets_time = sweep_targets(), now     # refreshed once a minute
                        if not nets and not nets_warned:
                            log("Could not read this PC's network addresses. Start me with the robot's "
                                "IP address instead (shown in the Arduino Serial Monitor).")
                            nets_warned = True
                    if nets and last_sweep == 0.0:
                        log("Asking every address on " + ", ".join(str(n) for n, _ in nets) + " ...")
                    for _, hosts in nets:
                        for h in hosts:
                            send_robot(hello, (h, args.robot_port))
                    last_sweep = now

            # ---- wait for traffic
            ready, _, _ = select.select([robot_sock, agent_sock], [], [], 0.05)

            data, addr = None, None
            if robot_sock in ready:
                try:
                    data, addr = robot_sock.recvfrom(4096)
                except OSError:
                    data = None
            if data is not None:
                if robot is None:
                    if is_answer(data, name):
                        robot = addr
                        last_rx = time.monotonic()
                        save_cached(name, addr[0])
                        log(f"Found '{name}' at {addr[0]} - linking it to the micro-ROS Agent.")
                elif addr == robot:
                    last_rx = time.monotonic()
                    if silent_reported:
                        log(f"'{name}' is back.")
                        silent_reported = False
                    if not is_ctrl(data):
                        rx_count += 1
                        try:
                            agent_sock.send(data)
                        except ConnectionRefusedError:
                            if not agent_warned:
                                log("The micro-ROS Agent is not answering on port "
                                    f"{args.agent_port}. Is it running?")
                                agent_warned = True
                        if not traffic_reported:
                            log("micro-ROS traffic is flowing. The robot appears in ROS 2 within a few seconds.")
                            traffic_reported = True

            if agent_sock in ready:
                try:
                    data = agent_sock.recv(65535)
                except ConnectionRefusedError:
                    data = None
                if data and robot:
                    send_robot(data, robot)
                    tx_count += 1
                    agent_warned = False

            # ---- robot gone quiet?
            if robot:
                quiet = time.monotonic() - last_rx
                if quiet > SILENT_AFTER_S and not silent_reported:
                    log(f"'{name}' has been silent for {SILENT_AFTER_S:.0f} s (switched off, out of WiFi "
                        "range or restarting). Still calling it ...")
                    silent_reported = True
                    traffic_reported = False
                if quiet > RESEARCH_AFTER_S and not args.robot:
                    log("Searching the network again in case its address changed ...")
                    candidates = [robot[0]]
                    robot = None
                    first_try_until = time.monotonic() + 2.0
                    last_sweep = 0.0
    except KeyboardInterrupt:
        log(f"Stopped. Packets robot->agent: {rx_count}, agent->robot: {tx_count}.")


def main():
    p = argparse.ArgumentParser(description="SprigLink: connect a SprigBot to the local micro-ROS Agent.")
    p.add_argument("robot", nargs="?", help="robot IP address (optional - found automatically if omitted)")
    p.add_argument("--name", default="sprigbot", help="ROBOT_NAME from config.h (default: sprigbot)")
    p.add_argument("--robot-port", type=int, default=8888, help="LINK_PORT from config.h (default: 8888)")
    p.add_argument("--agent-port", type=int, default=8888, help="local micro-ROS Agent UDP port (default: 8888)")
    run(p.parse_args())


if __name__ == "__main__":
    main()
