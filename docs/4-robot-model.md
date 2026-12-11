# 4 · See the robot model in RViz

The `sprigbot_description` package describes SprigBot for ROS 2: its shape, joints, sensor positions, masses and inertias. RViz uses it to draw the robot. Later, odometry and simulation use the same numbers.

![SprigBot model from four sides](../ros2/sprigbot_description/docs/sprigbot_views.png)

You built the package in [guide 2, step G](2-set-up-ros2.md#g-build-the-robot-model-package).

## View the model

```bash
ros2 launch sprigbot_description display.launch.py
```

RViz opens with the model, and a second window has sliders that turn the wheels.

## View it with the real robot

Start the Agent and the link as in [guide 3](3-connect-and-drive.md), then in another window:

```bash
ros2 launch sprigbot_description display.launch.py gui:=false
```

An orange cone in front of the robot shows the live distance reading. Hold your hand in front of the robot and the cone gets shorter.

The model stays in place when the robot drives, because nothing publishes the robot's position (`/odom`) yet. That is the next item on the [roadmap](../README.md#status-and-roadmap).

| Launch file | What it starts |
| --- | --- |
| `display.launch.py` | robot_state_publisher, the wheel sliders (`gui:=false` drops them) and RViz |
| `description.launch.py` | robot_state_publisher and joint_state_publisher only, for use with your own nodes |

## Frames

Frames follow [REP 103](https://www.ros.org/reps/rep-0103.html) and [REP 105](https://www.ros.org/reps/rep-0105.html): x forward, y left, z up, in metres. Positions are relative to `base_footprint`, the point on the floor under the middle of the wheel axle.

| Frame | x (mm) | y (mm) | z (mm) | What it is |
| --- | --- | --- | --- | --- |
| `base_footprint` | 0 | 0 | 0 | On the floor, under the axle midpoint |
| `base_link` | 0 | 0 | 16.64 | Axle midpoint: the point the robot turns about |
| `chassis_link` | 0 | 0 | 16.64 | The PCB chassis and everything fixed to it |
| `left_wheel_link`, `right_wheel_link` | 0 | ±40.0 | 16.64 | Wheels, turning about y |
| `caster_link` | 46.0 | 0 | 7.50 | Centre of the 15 mm caster ball |
| `tof_link` | 61.82 | 0 | 38.42 | Distance sensor window, x along the beam. The `frame_id` of `/range` |
| `line_sensor_1_link` … `line_sensor_5_link` | 54.19 / 59.19 | +31.0 … −31.0 | 20.02 | Line sensor faces, 1 = left, x pointing down |

## Adjusting the model to your robot

The kinematic values are xacro properties at the top of `ros2/sprigbot_description/urdf/sprigbot.urdf.xacro`:

| Property | Default | Meaning |
| --- | --- | --- |
| `wheel_radius` | 0.01664 m | Half of the 33.28 mm wheel diameter |
| `wheel_separation` | 0.080 m | Tyre centre to tyre centre |
| `caster_x` | 0.046 m | Caster ball centre ahead of the axle |
| `body_pitch` | 0.0 rad | Nose-down tilt of the body, if your robot sits tilted |

Change a value, then run `colcon build --symlink-install` in `~/ros2_ws` again and relaunch.

How the model was made from the CAD files, where the CAD and the real robot differ, and the mass budget: [package README](../ros2/sprigbot_description/README.md) and the [hardware section](../hardware/README.md).

**Next:** [5 · Experiment](5-experiment.md)
