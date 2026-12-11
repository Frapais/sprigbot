# 5 · Experiment

With the Agent and the link running ([guide 3](3-connect-and-drive.md)), everything below runs in another Ubuntu window. `Ctrl+C` stops a running command.

## Useful commands

| Command | What it shows or does |
| --- | --- |
| `ros2 node list` | Running nodes; SprigBot is `/sprigbot` |
| `ros2 topic list -t` | All topics with their message types |
| `ros2 topic echo /range` | Live distance readings |
| `ros2 topic hz /line_sensors` | How often a topic arrives (about 20 per second) |
| `ros2 topic info -v /cmd_vel` | Who publishes and subscribes, with their QoS |
| `ros2 run rqt_graph rqt_graph` | A picture of the nodes and topics |
| `ros2 topic pub -r 10 /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.04}}"` | Drive forward at 0.04 m/s until you press `Ctrl+C` |
| `ros2 topic pub --once /headlights std_msgs/msg/UInt8 "{data: 0}"` | Headlights off |
| `rqt` | The ROS 2 toolbox. Plugins > Topics > Topic Monitor shows live values; Plugins > Visualization > Plot graphs them (try `/range/range`) |

## Your first ROS 2 program

`pc/examples/wander.py` drives forward and turns away from anything closer than 25 cm:

```bash
python3 ~/sprigbot/pc/examples/wander.py
```

Change its behaviour without touching the code:

```bash
python3 ~/sprigbot/pc/examples/wander.py --ros-args -p speed:=0.04 -p clearance:=0.3
```

To edit it from Windows, open File Explorer, click **Linux > Ubuntu-24.04 > home > (your user) > sprigbot > pc > examples** in the left panel, and open `wander.py` in Notepad or VS Code.

Two rules apply to anything you write for SprigBot:

1. **Subscribe to its sensor topics with `qos_profile_sensor_data`.** The robot sends them "best effort", and a default (reliable) subscriber receives nothing.
2. **Publish `/cmd_vel` at least twice a second.** The robot stops itself 1 second after the last command.

## Calibrate the speed

`MAX_WHEEL_SPEED_MPS` in `config.h` tells the firmware how fast the wheels turn at full power. The default, 0.070 m/s, comes from the motor rating (40.4 rpm × π × 33.28 mm). Your robot's real value depends on its motors and battery, so measuring it makes `/cmd_vel` speeds match reality.

1. Clear about a metre of floor and mark the robot's starting point.
2. Send 100 commands at 10 per second:

   ```bash
   ros2 topic pub -r 10 -t 100 /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.05}}"
   ```

   The robot drives for about 10.9 seconds: 9.9 seconds of commands, then 1 second until its timeout stops it.
3. Measure the distance it travelled, `d`, in metres. At exactly 0.05 m/s it would be 0.545 m.
4. Set `MAX_WHEEL_SPEED_MPS` to `0.070 × d / 0.545` and flash again. For example, 0.50 m gives 0.064.

Small motors behave non-linearly near their starting point (`MIN_PWM`), so check again at 0.03 m/s. A more exact calibration routine, including the turning rate, is on the [roadmap](../README.md#status-and-roadmap).

## Ideas for next projects

- **Line follower.** Read `/line_sensors` and steer with `/cmd_vel`. The line sensors first need `PIN_MUX_SIG` confirmed (see the [known issue](../README.md#status-and-roadmap)).
- **Battery monitor.** Switch the headlights on when `/battery_state` drops below a level you choose.
- **Wall distance keeper.** Use `/range` to hold a fixed distance from a wall, with a simple P controller.
- **Plot while you drive.** Graph `/range/range` in rqt while you drive with the keyboard.

Mapping and navigation (Nav2) need a good position estimate. SprigBot has no wheel encoders, so that starts with the odometry model on the roadmap.
