# Firmware

The Arduino sketch that runs on SprigBot's Sprig-C3 (ESP32-C3). It makes the robot a micro-ROS node called `/sprigbot`, reachable over Wi-Fi through [SprigLink](../docs/how-spriglink-works.md).

How to install and flash it: [guide 1](../docs/1-flash-the-robot.md).

## Files

| File | What it is |
| --- | --- |
| `SprigBot_microROS/config.h` | **The only file you normally edit:** Wi-Fi, pins, drive tuning, safety limits, publish rates |
| `SprigBot_microROS/SprigBot_microROS.ino` | Motors, sensors, headlights, micro-ROS node, safety logic, status line |
| `SprigBot_microROS/sprig_link.h`, `sprig_link.cpp` | SprigLink: the micro-ROS transport where the PC calls the robot |
| `libraries/micro_ros_arduino-2.0.8-jazzy-esp32c3.zip` | The micro-ROS library with an ESP32-C3 build ([details](libraries/README.md)) |

## What it does

- **Subscribes** to `/cmd_vel` (drive) and `/headlights` (brightness).
- **Publishes** `/range` (VL53L0X, about 20 Hz), `/line_sensors` (5 raw values, 20 Hz) and `/battery_state` (MAX17048, 1 Hz).
- **Stops the motors** 1 s after the last `/cmd_vel`, and whenever Wi-Fi or the PC link drops.
- **Blocks forward motion** closer than 120 mm to an obstacle.
- **Double-blinks the headlights** below 10 % battery.
- **Prints a status line** on the Serial Monitor every 5 s: connection state, commands received, distance and battery.
- **Keeps one micro-ROS session per robot.** The client key comes from the chip's MAC address, so after a reconnect the Agent replaces the old session instead of showing a second `/sprigbot`.

Topic details: [ROS 2 interface reference](../docs/ros2-interface.md).

## Build requirements

| Item | Version or setting |
| --- | --- |
| Arduino core | esp32 by Espressif Systems **3.3.13** (the sketch refuses other 3.x minor versions and 4.x) |
| Board | ESP32C3 Dev Module, USB CDC On Boot **Enabled**, Partition Scheme **Huge APP** |
| Libraries | micro_ros_arduino from `libraries/`, VL53L0X by Pololu 1.3.1 |

The sketch builds with no warnings from its own files and uses about 1.1 MB of flash and 76 KB of RAM.

## Pins

| GPIO | Function |
| --- | --- |
| 4, 5 | Left motor driver inputs A, B |
| 6, 7 | Right motor driver inputs A, B |
| 8, 20, 21 | 74HC4051 multiplexer select S0, S1, S2 |
| 0 or 1 | 74HC4051 output (Z/COM) to the ADC: `PIN_MUX_SIG`, to be confirmed |
| 2, 3 | I2C SDA, SCL: VL53L0X and MAX17048 |
| 9 | Headlight MOSFET gate (also the BOOT pin) |

GPIO 20 and 21 are the ESP32-C3's UART0 pins, which is why USB CDC On Boot must be Enabled.
