# 3 · Connect and drive

Every session uses three Ubuntu windows: the micro-ROS Agent, the link to the robot, and one for your commands. In Windows Terminal, open more Ubuntu tabs from the down arrow next to the tab.

**Before you start:** switch the robot on and give it a few seconds to join Wi-Fi. The USB cable and Serial Monitor are optional from now on.

## Window 1: the micro-ROS Agent

```bash
ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888
```

The Agent turns the robot's micro-ROS packets into normal ROS 2 topics. It listens only inside Ubuntu.

## Window 2: the link to the robot

Use the robot address from the Serial Monitor ([guide 1, step 11](1-flash-the-robot.md#steps)):

```bash
python3 ~/sprigbot/pc/sprigbot_link.py 192.168.1.57
```

You should see:

```text
19:02:11 Looking for robot 'sprigbot' at 192.168.1.57 ...
19:02:11 Found 'sprigbot' at 192.168.1.57 - linking it to the micro-ROS Agent.
19:02:12 micro-ROS traffic is flowing. The robot appears in ROS 2 within a few seconds.
```

The link remembers the address. Next time you can leave it out, and it also searches your network if the robot's address has changed. The Serial Monitor shows `[link] PC link at ...` and then `[ros] connected - node 'sprigbot' is live in ROS 2`.

## Window 3: check and drive

1. **Check that the robot is in ROS 2:**

   ```bash
   ros2 node list
   ros2 topic echo /range --once
   ```

   The first line lists `/sprigbot`. If it doesn't, run `ros2 daemon stop` and try again.

2. **Drive with the keyboard:**

   ```bash
   ros2 run teleop_twist_keyboard teleop_twist_keyboard --ros-args -p speed:=0.05 -p turn:=1.2
   ```

   Click inside that window so it gets your key presses.

   | Key | Motion |
   | --- | --- |
   | `i` / `,` | Forward / backward |
   | `j` / `l` | Spin left / right |
   | `u` `o` / `m` `.` | Curve forward / curve backward |
   | `k` | Stop now |
   | `q` / `z` | All speeds up / down 10 % |

   The robot moves while you hold a key and stops 1 second after you let go. `speed:=0.05 turn:=1.2` suits SprigBot's top speed of 0.07 m/s and 1.75 rad/s. Once the wheels turn the right way, take the robot off its stand.

## The robot's own safety rules

These work even if ROS 2 crashes:

- It stops 1 second after the last `/cmd_vel` message.
- It stops when Wi-Fi or the PC link drops.
- It won't drive forward into anything closer than 120 mm. Turning and reversing still work.
- The headlights double-blink below 10 % battery.

## More ways to control it

**Drive with the mouse.** Run `ros2 run rqt_robot_steering rqt_robot_steering`. Check that the topic box says `/cmd_vel`, and **untick the "stamped" checkbox**: the plugin sends the stamped message type by default, which SprigBot ignores. Then drag the sliders.

**Headlights.** The number is the brightness, from 0 (off) to 100:

```bash
ros2 topic pub --once /headlights std_msgs/msg/UInt8 "{data: 60}"
```

**Sensor values:**

```bash
ros2 topic echo /battery_state --once
ros2 topic echo /line_sensors --once
ros2 topic hz /range
```

**See the robot and its distance reading in RViz:** [guide 4](4-robot-model.md).

## Finish

Press `Ctrl+C` in each window. The robot stops its motors by itself and waits for the next session.

**Next:** [4 · See the robot model in RViz](4-robot-model.md)
