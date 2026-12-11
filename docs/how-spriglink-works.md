# How SprigLink works

Every packet that reaches your PC from the robot is a reply to a packet your PC sent first. Windows and WSL let replies in by default, so nothing on the PC has to be opened up.

## The problem with standard micro-ROS over Wi-Fi

In the usual setup the robot sends its packets to the PC on UDP port 8888 by itself. With ROS 2 inside WSL, three things then block those packets:

- Windows Firewall, which needs a rule for the Agent.
- WSL's default NAT networking, which needs a port forward into WSL, or a switch to "mirrored" networking.
- WSL's own Hyper-V firewall, which since Windows 11 22H2 blocks incoming connections to WSL by default.

## What SprigLink changes

SprigLink reverses who speaks first:

1. The robot listens on UDP port 8888 and never sends anything on its own.
2. On the PC, `sprigbot_link.py` sends the robot a small "hello" with the robot's name twice a second.
3. The robot answers and sends its micro-ROS packets back to wherever the hello came from.
4. `sprigbot_link.py` passes those packets, unchanged, to the micro-ROS Agent on the same PC, and the Agent's replies back to the robot.

```mermaid
sequenceDiagram
    participant R as SprigBot<br/>(listens on UDP 8888)
    participant L as sprigbot_link.py<br/>(WSL)
    participant A as micro-ROS Agent<br/>(WSL, udp4 port 8888)
    L->>R: hello + robot name, every 0.5 s
    R-->>L: answer + robot name
    R-->>L: micro-ROS packets
    L->>A: same packets, unchanged
    A->>L: Agent's packets
    L->>R: forwarded to the robot
```

The micro-ROS packets are the standard ones. Only the first contact is turned around, so the Agent is the normal, unmodified micro-ROS Agent, and the robot's firmware uses the standard micro-ROS library with a small custom transport (`firmware/SprigBot_microROS/sprig_link.cpp`).

## Finding the robot

Given an address (`python3 sprigbot_link.py 192.168.1.57`), the link only talks to that address.

Without an address, it first tries the address it remembered last time, in `~/.sprigbot/`. If the robot doesn't answer within 2 seconds, it sends one hello to each address on the PC's local networks every 3 seconds, until the robot answers. Each round is about 10 KB, all on your own network. If the robot goes silent for 15 seconds, the link searches again in case the robot's address changed.

## What this means for safety

- ROS 2 and the Agent run inside WSL's private virtual network. Nothing on your home network can reach them, and they aren't visible as ROS 2 nodes to other computers.
- Windows gets no new firewall rule, open port, port forward or changed network profile.
- The robot answers any device on your Wi-Fi that knows its name, just as standard micro-ROS has no passwords. Use it on your home network, not on public Wi-Fi.
- The robot stops its motors when the link drops, and 1 second after the last drive command.

## Designs that were ruled out

| Option | Why not |
| --- | --- |
| ROS 2 directly on Windows | Neither RoboStack nor the official Windows build ships the micro-ROS Agent |
| USB cable instead of Wi-Fi | The Agent's Windows build has no serial support. Passing USB into WSL needs usbipd-win, whose installer adds a firewall rule for all local subnets |
| Standard micro-ROS Wi-Fi | Needs the three PC-side changes above |
