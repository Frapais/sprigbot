# sprigbot_description

URDF model, meshes and RViz view of **SprigBot**, a small differential-drive robot built on the Sprig-C3 (ESP32-C3) running micro-ROS. ROS 2 Jazzy.

![SprigBot model, four views](docs/sprigbot_views.png)

## Quick start (Ubuntu 24.04 / WSL)

This package is part of the [SprigBot repository](../../README.md). With the repository in `~/sprigbot` ([guide 2](../../docs/2-set-up-ros2.md)):

```bash
sudo apt install -y ros-jazzy-xacro ros-jazzy-joint-state-publisher-gui
mkdir -p ~/ros2_ws/src
ln -s ~/sprigbot/ros2/sprigbot_description ~/ros2_ws/src/sprigbot_description
cd ~/ros2_ws
colcon build --symlink-install
source install/setup.bash
ros2 launch sprigbot_description display.launch.py
```

| Launch file | What it does |
| --- | --- |
| `display.launch.py` | Model in RViz with sliders for the wheels. `gui:=false` drops the sliders |
| `description.launch.py` | Publishes `/robot_description` and the TF tree only, for use with the real robot or your own nodes |

With the real robot connected (micro-ROS Agent and SprigBot link running), `display.launch.py gui:=false` also shows the live `/range` reading as an orange cone in front of the distance sensor.

## Frames

Frames follow REP 103 and REP 105: x forward, y left, z up, metres. Positions below are relative to `base_footprint`, the floor point under the midpoint of the wheel axle.

| Frame | x (mm) | y (mm) | z (mm) | Notes |
| --- | --- | --- | --- | --- |
| `base_footprint` | 0 | 0 | 0 | On the floor |
| `base_link` | 0 | 0 | 16.64 | Midpoint of the wheel axle: the turning centre |
| `chassis_link` | 0 | 0 | 16.64 | PCB chassis and everything fixed to it |
| `left_wheel_link` / `right_wheel_link` | 0 | ±40.0 | 16.64 | Continuous joints about y |
| `caster_link` | 46.0 | 0 | 7.50 | Centre of the 15 mm caster ball |
| `tof_link` | 61.82 | 0 | 38.42 | VL53L0X window, x along the beam. `frame_id` of `/range` |
| `line_sensor_1_link` ... `5` | 54.19 / 59.19 | +31.0 ... −31.0 | 20.02 | ITR8307 faces, 1 = left, x pointing down |

## Dimensions and where they come from

| Quantity | Value | Source |
| --- | --- | --- |
| Wheel diameter / width | 33.28 / 7.0 mm | Measured |
| Wheel separation (tyre centre to centre) | 80.0 mm | Measured |
| Caster: ball diameter, distance ahead of the axle | 15 mm, 46.0 mm | Measured |
| Axle to back edge of the PCB | 15.3 mm | CAD (measured 15) |
| PCB outline | 77.5 × 79.0 × 1.6 mm | PCB design |
| Axle below the PCB underside | 5.0 mm | Assembly, after the correction below |
| VL53L0X window above the PCB underside | 16.8 mm | PCB design (measured 16) |
| Line sensor spacing, outer pair set back | 15.5 mm, 5.0 mm | PCB design (measured 16, 3.5) |
| Total mass | 134 g | Measured |

Kinematic values (wheel radius, separation, caster) are xacro properties at the top of `urdf/sprigbot.urdf.xacro`. Change them there after calibrating; nothing else needs editing.

## How the meshes were made

`tools/export_meshes.py` reads `SprigBot_PCB.step` (board and everything mounted on it) and `SprigBot_Assembly.step` (Sprig-C3, gearmotors, brackets, wheel). It moves both into the `base_link` frame, groups parts by type and writes one STL per group (`meshes/visual/`).

Changes made to the CAD:
- **Left motor group raised 4.0 mm.** In the assembly the left bracket floats 4 mm under the PCB while the right one is flush. Both axles now sit 5.0 mm below the PCB.
- **Wheel resized.** The CAD wheel is 28.6 × 8.6 mm. It is scaled to the measured 33.28 × 7 mm, and the outer ring is coloured as the rubber tyre.
- **Caster replaced.** The assembly's caster has an 8 mm ball. The model uses the measured 15 mm ball with a simplified housing.
- **VL53L0X from the PCB file.** The assembly places the breakout directly on the board; the PCB design has it on its header pins, matching the robot.
- Silkscreen and copper layers are left out. Colours are set in the xacro (`materials`), not taken from the CAD.

`tools/render_urdf.py` draws the four views in `docs/` from the expanded URDF (`xacro urdf/sprigbot.urdf.xacro > /tmp/sprigbot.urdf`). The scripts need `cadquery-ocp<8`, `trimesh`, `fast-simplification`, `urdf-parser-py` and `matplotlib` (pip).

## Mass model

The total (134 g) is measured. The part masses are typical values for these parts, and what is left (about 8 g of wires, solder and screws) is spread over the board. `tools/mass_model.py` computes the centre of mass and inertias written into the xacro.

| Part | Mass |
| --- | --- |
| 18650 cell | 46 g |
| Two gearmotors with brackets | 21 g |
| PCB | 17 g |
| Caster: steel 15 mm ball + housing | 16.9 g |
| Battery holder | 6 g |
| Sprig-C3 | 5 g |
| Wheels | 2 × 3.5 g |
| Connectors, sensors, LEDs, SMD parts | 7 g |
| Wires, solder, screws (remainder) | 8.1 g |

Result: the centre of mass is about **24 mm ahead of the axle**, so the caster carries about **53 %** of the weight and each drive wheel about 24 %. To check it, put the robot on books of equal height with only the caster point on a kitchen scale: 53 % would read about 71 g.

## Open points

- **Wheel separation.** The assembly CAD has 72.1 mm between tyre centres; the robot measures 80 mm, which is what the model uses. The value that matters for driving is the *effective* separation, which a spin-in-place calibration will give.
- **Board height.** The model puts the PCB underside 21.6 mm above the floor (5.0 mm above a 16.64 mm wheel radius); the robot measures 20.7 mm. The difference is probably tyre compression under load, which would also make the effective rolling radius about 15.7 mm. A roll test (10 wheel turns ÷ 10π) will settle it.
- **Line sensor height.** The model gives 20.0 mm from the floor to the sensor faces; the robot measures 17 mm. If the robot sits slightly nose-down, set `body_pitch` (radians, positive = nose down).

## License

Apache-2.0 (see `LICENSE`).
