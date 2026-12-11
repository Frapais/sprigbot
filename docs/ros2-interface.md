# ROS 2 interface reference

SprigBot is one ROS 2 node, `/sprigbot`, with two inputs and three sensor outputs. Set the node name with `ROBOT_NAME` in `firmware/SprigBot_microROS/config.h`.

## Topics

| Topic | Type | Direction | Meaning and units | Rate | QoS |
| --- | --- | --- | --- | --- | --- |
| `/cmd_vel` | `geometry_msgs/msg/Twist` | to the robot | `linear.x` forward speed in m/s, `angular.z` turn rate in rad/s (positive = left). Other fields are ignored. Stops 1 s after the last message | as sent | best effort (accepts reliable publishers too) |
| `/headlights` | `std_msgs/msg/UInt8` | to the robot | `data` 0 = off, 1–100 = brightness %. The low-battery blink overrides it | as sent | reliable |
| `/range` | `sensor_msgs/msg/Range` | from the robot | `range` in metres, `+inf` = nothing within 2 m. Frame `tof_link`, field of view 0.44 rad, min 0.03 m, max 2.0 m | about 20 Hz | best effort |
| `/line_sensors` | `std_msgs/msg/UInt16MultiArray` | from the robot | `data` = 5 raw ADC values, 0–4095, left to right | 20 Hz | best effort |
| `/battery_state` | `sensor_msgs/msg/BatteryState` | from the robot | `voltage` in V, `percentage` 0–1, `power_supply_status` 1 = charging, 2 = discharging, 4 = full. Unmeasured fields are NaN | 1 Hz | best effort |

Subscribe to the three sensor topics with `qos_profile_sensor_data` (Python) or `rclcpp::SensorDataQoS()` (C++). A default reliable subscriber receives nothing from a best-effort publisher.

Timestamps use the PC's clock: the robot synchronises with the Agent when it connects, and every minute after that.

## Driving limits

| Quantity | Value | From |
| --- | --- | --- |
| Top wheel speed | 0.070 m/s | 40.4 rpm × π × 33.28 mm |
| Top spin rate | 1.75 rad/s | 2 × 0.070 m/s ÷ 0.080 m wheel separation |
| Command timeout | 1 s | `CMD_TIMEOUT_MS` |
| Collision guard | 120 mm | `COLLISION_GUARD_MM`; blocks forward motion only |

The firmware converts each `/cmd_vel` to left and right wheel speeds, `v ∓ ω × 0.040 m`, and scales them to PWM with `MAX_WHEEL_SPEED_MPS`. When a command asks for more than full power, both wheels are scaled down together, so the robot keeps the shape of the turn.

## TF frames

The [robot model](4-robot-model.md#frames) publishes the frames `base_footprint`, `base_link`, `chassis_link`, `left_wheel_link`, `right_wheel_link`, `caster_link`, `tof_link` and `line_sensor_1_link` to `line_sensor_5_link`.

## micro-ROS limits

The micro-ROS library uses its official memory settings: 1 node, up to 10 publishers, 5 subscriptions, 1 service and 1 client, and messages up to 512 bytes on best-effort topics. SprigBot uses 3 publishers and 2 subscriptions, so there is room to add topics in the firmware.
