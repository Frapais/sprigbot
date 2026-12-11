# SprigBot

**A palm-sized, open-source ROS 2 robot built on the ESP32-C3.**

![SprigBot, rendered from its ROS 2 model](docs/images/sprigbot_model.png)

SprigBot is a small two-wheeled robot, 8 × 9 cm and 134 g, built around the Sprig-C3 (ESP32-C3) board. It runs micro-ROS firmware and joins ROS 2 Jazzy over Wi-Fi as an ordinary ROS 2 node. You drive it with standard ROS tools, see it in RViz and write your own nodes in Python.

It is meant as a learning platform. Everything is in this repository: firmware, PC software, the ROS 2 robot model, PCB drawings and CAD files.

## Why it is easy to start with

- **Windows 11 PC, no network changes.** ROS 2 runs in Ubuntu inside WSL 2. You don't touch the Windows firewall, port forwarding or WSL network settings, because the PC always contacts the robot first ([how SprigLink works](docs/how-spriglink-works.md)).
- **micro-ROS on the ESP32-C3 in the Arduino IDE.** The official micro-ROS Arduino library has no ESP32-C3 build. This repository includes one, built from the same sources ([details](firmware/libraries/README.md)).
- **Pinned versions that work together.** Every tool and library has a tested version, listed in each guide.
- **An accurate robot model.** The URDF combines the CAD files with measurements of the real robot, including masses and inertias.

## At a glance

| Part | Details |
| --- | --- |
| Controller | Sprig-C3: ESP32-C3, Wi-Fi, USB-C |
| Drive | Two micro metal gearmotors (40.4 rpm), 33.28 mm rubber wheels, 15 mm ball caster |
| Speed | 0.07 m/s straight, 1.75 rad/s spinning in place |
| Sensors | VL53L0X distance sensor (to 2 m), 5 × ITR8307 line sensors, MAX17048 battery gauge |
| Power | One 18650 Li-ion cell |
| Lights | Two dimmable 5 mm headlights |
| Software | micro-ROS (Jazzy) firmware · ROS 2 Jazzy on Ubuntu 24.04 (WSL 2) |

## ROS 2 interface

SprigBot appears in ROS 2 as one node, `/sprigbot`.

| Topic | Type | Direction |
| --- | --- | --- |
| `/cmd_vel` | `geometry_msgs/msg/Twist` | to the robot: drive |
| `/headlights` | `std_msgs/msg/UInt8` | to the robot: brightness 0–100 % |
| `/range` | `sensor_msgs/msg/Range` | from the robot, about 20 Hz |
| `/line_sensors` | `std_msgs/msg/UInt16MultiArray` | from the robot, 20 Hz |
| `/battery_state` | `sensor_msgs/msg/BatteryState` | from the robot, 1 Hz |

Units, QoS and frames: [ROS 2 interface reference](docs/ros2-interface.md).

## How it fits together

```mermaid
flowchart LR
  subgraph PC["Windows 11 PC · Ubuntu 24.04 in WSL 2"]
    ROS["ROS 2 Jazzy<br/>teleop · RViz · your nodes"]
    AGENT["micro-ROS Agent<br/>UDP 8888, local only"]
    LINK["sprigbot_link.py<br/>(SprigLink)"]
  end
  subgraph BOT["SprigBot"]
    FW["micro-ROS firmware<br/>node /sprigbot"]
  end
  ROS <-->|DDS topics| AGENT
  AGENT <-->|XRCE packets| LINK
  LINK -->|"1 · hello"| FW
  FW -->|"2 · replies"| LINK
```

## Get started

Follow the guides in order. The first two are one-time setup.

| Step | Guide | Where | Time |
| --- | --- | --- | --- |
| 1 | [Flash the robot](docs/1-flash-the-robot.md) | Windows, Arduino IDE | 25 min |
| 2 | [Set up ROS 2 and the micro-ROS Agent](docs/2-set-up-ros2.md) | Ubuntu in WSL | 15 min + about 45 min of downloads and builds |
| 3 | [Connect and drive](docs/3-connect-and-drive.md) | Ubuntu in WSL | 2 min each session |
| 4 | [See the robot model in RViz](docs/4-robot-model.md) | Ubuntu in WSL | 10 min |
| 5 | [Experiment](docs/5-experiment.md): your first ROS 2 program, calibration | Ubuntu in WSL | — |

Something not working? See [Troubleshooting](docs/troubleshooting.md).

## What's in this repository

```text
sprigbot/
├── firmware/
│   ├── SprigBot_microROS/      Arduino sketch for the robot (edit config.h only)
│   └── libraries/              micro-ROS Arduino library with the ESP32-C3 build
├── pc/
│   ├── sprigbot_link.py        SprigLink: connects the robot to the micro-ROS Agent
│   └── examples/wander.py      first ROS 2 program: drive and avoid obstacles
├── ros2/
│   └── sprigbot_description/   ROS 2 package: URDF, meshes, RViz view
├── hardware/                   specifications, pin map, CAD, PCB drawings, photos
└── docs/                       step-by-step guides and reference
```

The [hardware section](hardware/README.md) has the dimensions, pin map, parts, mass budget, STEP files and PCB drawings.

## Status and roadmap

**Working:** driving from `/cmd_vel` with on-robot safety stops, the distance sensor, battery reporting, headlights, and the robot model in RViz.

**Known issue:** the line sensors don't read yet. The multiplexer's output pin (`PIN_MUX_SIG`, GPIO 0 or 1) still has to be confirmed on the hardware.

**Next:**
- Position estimate (`/odom`) from the commanded wheel speeds, corrected for battery voltage. SprigBot has no wheel encoders, so a good model and calibration matter.
- A calibration routine for the real wheel radius and wheel separation.
- An optional IMU (gyro) for better heading.
- A Gazebo simulation of the robot.

## Contributing

Issues and pull requests are welcome: bug reports, fixes to the guides, new examples, hardware improvements. If something in a guide didn't work for you, please open an issue with the step and the exact message you saw.

## License

Released under the [Apache License 2.0](LICENSE).

The bundled micro-ROS Arduino library keeps its own Apache-2.0 licence and third-party notices, which are inside its zip file.

## Acknowledgements

Built on [ROS 2](https://docs.ros.org/en/jazzy/), [micro-ROS](https://micro.ros.org/), eProsima's [Micro XRCE-DDS](https://github.com/eProsima/Micro-XRCE-DDS-Agent), Espressif's [Arduino core for the ESP32](https://github.com/espressif/arduino-esp32) and Pololu's [VL53L0X library](https://github.com/pololu/vl53l0x-arduino).

SprigBot is designed by Sprig Labs.
