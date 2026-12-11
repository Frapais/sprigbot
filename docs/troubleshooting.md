# Troubleshooting

Find the symptom, then try the fixes in order. Two places show what the robot is doing:

- **The Serial Monitor** (115200 baud, USB cable). Every 5 seconds the robot prints a line like `[status] ROS connected | cmd_vel received: 27 | range: 412 mm | battery: 76 %`.
- **The link window** (`sprigbot_link.py`). It says when it finds the robot, when traffic flows, and when the robot goes silent.

## Installing

| Symptom | Fix |
| --- | --- |
| WSL install fails mentioning virtualization (for example `0x80370102`) | Virtualization is switched off in the PC's firmware (BIOS/UEFI). Your PC maker's support page shows the switch |
| A download stops, or `Temporary failure resolving` | Check your internet connection. Pause any VPN, run `wsl --shutdown` in Terminal, open Ubuntu and repeat the step |
| `$ROS_DISTRO` prints nothing | Run `source /opt/ros/jazzy/setup.bash`, then do [guide 2, step E](2-set-up-ros2.md#e-load-ros-2-in-every-new-ubuntu-window) |
| `Package 'micro_ros_agent' not found` | Run `source ~/microros_ws/install/local_setup.bash`, or redo [guide 2, step D](2-set-up-ros2.md#d-build-the-micro-ros-agent) |
| `Package 'sprigbot_description' not found` | Run `source ~/ros2_ws/install/setup.bash`, or redo [guide 2, step G](2-set-up-ros2.md#g-build-the-robot-model-package) |
| RViz, rqt or turtlesim windows never appear | Run `wsl --update`, then `wsl --shutdown`, and try again |

## Flashing

| Symptom | Fix |
| --- | --- |
| No COM port appears when you plug in the robot | Try another USB-C cable; many carry power only |
| `Failed to connect to ESP32-C3` | Hold BOOT, press and release RESET, release BOOT, upload again, then press RESET |
| Serial Monitor stays empty | USB CDC On Boot must be Enabled. Set 115200 baud, then press RESET |
| `VL53L0X : NOT FOUND` | Check the SDA (GPIO 2) and SCL (GPIO 3) wiring and that the sensor's XSHUT pin is high. `/range` isn't published until the sensor is found |
| `MAX17048 : NOT FOUND` | The battery gauge shares the same I2C pins. `/battery_state` isn't published until it's found |
| Build errors | See the table in [guide 1](1-flash-the-robot.md#if-the-build-stops-with-a-message) |

## Connecting

| Symptom | Fix |
| --- | --- |
| Serial Monitor stops at `[wifi] joining` | Use a 2.4 GHz network and check the capitalisation of the name and password. Try `WIFI_LOW_TX_POWER 1` |
| The link keeps "Looking for robot" or "Asking every address" | The PC and robot must be on the same network, and not a guest network, which stops devices seeing each other. Give the link the robot's address from the Serial Monitor |
| Robot found, but no "traffic is flowing" line | `ROBOT_NAME` in `config.h` must match the link (default `sprigbot`). For another name, add `--name yourname` |
| `The micro-ROS Agent is not answering on port 8888` | Start the Agent in its own window first ([guide 3](3-connect-and-drive.md#window-1-the-micro-ros-agent)) |
| The Agent says `address already in use` | Another Agent is already running. Close the other window, or find it with `ps aux \| grep micro_ros_agent` |
| Traffic is flowing but `ros2 node list` has no `/sprigbot` | Wait 5 seconds, then run `ros2 daemon stop` and try again |
| Two `/sprigbot` nodes | A stale session from before a restart. Stop the Agent and the link with `Ctrl+C` and start them again |
| `ros2 topic echo` works but your own program gets no sensor data | Subscribe with `qos_profile_sensor_data` |

## Driving

| Symptom | Fix |
| --- | --- |
| Nothing moves | Click inside the teleop window so it gets the keys. Check the link window still shows traffic, and that `cmd_vel received` in the Serial Monitor goes up while you drive |
| It won't drive forward but turns fine | The collision guard: something is within 120 mm of the distance sensor |
| Wheels hum but don't turn at low speed | Raise `MIN_PWM`, or lower `MOTOR_PWM_HZ` to 1000–5000 |
| One wheel runs backwards | Set `INVERT_LEFT` or `INVERT_RIGHT` to `1` |
| Forward is right but left and right turns are swapped | Swap the left and right motor pin numbers in `config.h` |
| The board resets when the motors start | The supply sags. Charge the battery, and add a 100–470 µF capacitor near the board and motor drivers |
| Headlights flash briefly at power-on | Normal: GPIO 9 is also the BOOT pin. Don't press BOOT while they are on |
| Robot Steering in rqt does nothing | Untick its "stamped" checkbox |

Still stuck? Open an issue with the step you were on, the exact message, the Serial Monitor status line and the output of `printenv | grep -E "ROS|RMW"`.
