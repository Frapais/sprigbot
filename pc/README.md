# PC software

These programs run in Ubuntu (WSL) on your PC. They need only Python 3 and, for the examples, ROS 2 Jazzy.

## `sprigbot_link.py`: SprigLink

Connects SprigBot to the micro-ROS Agent running on the same PC. The PC always speaks first, so Windows needs no firewall or network changes ([how it works](../docs/how-spriglink-works.md)). It uses only the Python standard library.

Start the Agent first, then:

```bash
python3 ~/sprigbot/pc/sprigbot_link.py 192.168.1.57
```

| Argument | Default | Meaning |
| --- | --- | --- |
| `robot` (optional) | remembered address, then a network search | The robot's IP address, shown in the Serial Monitor |
| `--name` | `sprigbot` | `ROBOT_NAME` from `config.h` |
| `--robot-port` | `8888` | `LINK_PORT` from `config.h` |
| `--agent-port` | `8888` | UDP port of the local micro-ROS Agent (`udp4 --port`) |

It remembers the robot's address in `~/.sprigbot/<name>.ip`.

Press `Ctrl+C` to stop. It prints how many packets it passed each way.

## `examples/wander.py`: a first ROS 2 program

Drives forward and turns away from anything closer than 25 cm. It shows the two rules for SprigBot programs: subscribe to sensors with `qos_profile_sensor_data`, and publish `/cmd_vel` faster than once a second.

```bash
python3 ~/sprigbot/pc/examples/wander.py --ros-args -p speed:=0.04 -p clearance:=0.3
```

| Parameter | Default | Meaning |
| --- | --- | --- |
| `speed` | 0.05 m/s | Forward speed |
| `turn` | 1.2 rad/s | Turning speed when something is close |
| `clearance` | 0.25 m | Turn when something is closer than this |

More in [guide 5](../docs/5-experiment.md).
