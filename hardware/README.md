# Hardware

SprigBot's PCB is also its chassis. The Sprig-C3 controller plugs into it on pin headers, the 18650 cell sits across it in a holder, two gearmotors hang underneath at the back, and a ball caster supports the front.

| Model (from the CAD files) | PCB, bottom side |
| --- | --- |
| ![SprigBot model](../docs/images/sprigbot_model.png) | ![SprigBot PCB bottom](pcb/pcb_bottom_render.png) |

## Specifications

| Item | Value | Source |
| --- | --- | --- |
| Size | 77.5 mm long × 87 mm wide (over the tyres) × about 44.5 mm high | PCB drawing, measured |
| Mass | 134 g with battery | Measured |
| PCB | 77.5 × 79.05 mm, 1.6 mm FR-4 | PCB drawing |
| Ground clearance | 20.7 mm, floor to PCB underside | Measured |
| Wheels | 33.28 mm diameter, rubber tyres 7 mm wide, 80 mm apart (centre to centre) | Measured |
| Axle | 15 mm in front of the back edge of the PCB | Measured |
| Caster | 15 mm ball, centred, 46 mm ahead of the axle | Measured |
| Motors | Micro metal gearmotors, 40.4 rpm at 3.7 V | Motor rating |
| Top speed | 0.070 m/s straight, 1.75 rad/s spinning in place | Calculated from the above |
| Battery | One 18650 Li-ion cell; the holder runs across the robot, 13 mm behind the caster ball | Measured |
| Controller | Sprig-C3 behind the battery, between the wheels, on 2.54 mm female headers | — |

The robot is symmetric left to right. Its centre of mass is about 24 mm ahead of the axle, so the caster carries roughly half the weight (estimated from the mass budget below).

## Sprig-C3 controller

| Item | Details |
| --- | --- |
| Chip | ESP32-C3 (RISC-V, Wi-Fi 2.4 GHz), 4 MB flash |
| USB | USB-C, for flashing and the Serial Monitor |
| On board | MAX17048 battery fuel gauge on I2C, BOOT and RESET buttons |

## Pin map

| GPIO | Connected to | Note |
| --- | --- | --- |
| 4, 5 | Left motor driver, inputs A and B | PWM, 20 kHz |
| 6, 7 | Right motor driver, inputs A and B | PWM, 20 kHz |
| 8 | 74HC4051 select S0 | Strapping pin, fine as an output after boot |
| 20, 21 | 74HC4051 select S1, S2 | UART0 pins: USB CDC On Boot must be Enabled |
| 0 or 1 | 74HC4051 output Z/COM | **To be confirmed** (`PIN_MUX_SIG`) |
| 2 | I2C SDA | VL53L0X and MAX17048 |
| 3 | I2C SCL | VL53L0X and MAX17048 |
| 9 | Headlight MOSFET gate | Also the BOOT pin: the lights flash at power-on |

The same map, with every setting, is in [`firmware/SprigBot_microROS/config.h`](../firmware/SprigBot_microROS/config.h).

## Parts on the SprigBot PCB

Reference designators are those of the PCB design file and the [assembly drawings](pcb/SprigBot_PCB_Drawings.pdf).

| Ref | Part | Function |
| --- | --- | --- |
| H1, H2 | 2.54 mm female headers | Socket for the Sprig-C3 |
| BT1 | 18650 holder | Battery |
| U2, U3 | SOP-8 2-input H-bridge driver | One per motor. *Part number to add* |
| U5 | 74HC4051 (SOP-16) | 8-channel analog multiplexer for the line sensors |
| KEY1–KEY5 | ITR8307 reflective opto sensor | Line sensors, KEY1 = left |
| U8 | VL53L0X breakout | Distance sensor, on header pins at the front |
| LED1, LED2 | 5 mm LEDs | Headlights |
| Q1 | SOT-23 MOSFET | Headlight switch |
| U7, L1, D1 | SOT-23-6 regulator, 7 × 6.6 mm inductor, SMA diode | Switching power supply. *Part numbers to add* |
| CN1 | 2-pin connector (KH-A2001WF-02A) | *Function to add* |
| S1–S4 | 3-pin 2.54 mm headers | *Function to add* |
| R1–R16, C1–C10 | 0603 and 0805 resistors and capacitors | — |

Off the PCB: two micro metal gearmotors with brackets, two 33.28 mm wheels, a 15 mm ball caster, and an 18650 cell.

## PCB drawings

[`pcb/SprigBot_PCB_Drawings.pdf`](pcb/SprigBot_PCB_Drawings.pdf) has four pages: top and bottom assembly (part positions), the outline with dimensions, and the bottom render.

| Outline and dimensions | Top assembly | Bottom assembly |
| --- | --- | --- |
| ![PCB dimensions](pcb/pcb_dimensions.png) | ![Top assembly](pcb/pcb_top_assembly.png) | ![Bottom assembly](pcb/pcb_bottom_assembly.png) |

## CAD files

| File | Contents |
| --- | --- |
| [`cad/SprigBot_Assembly.step.zip`](cad/SprigBot_Assembly.step.zip) | The whole robot: PCB, Sprig-C3, motors, brackets, wheels, caster. STEP, millimetres. 59 MB unzipped |
| [`cad/SprigBot_PCB.step.zip`](cad/SprigBot_PCB.step.zip) | The SprigBot PCB with all its components, exported from EasyEDA. STEP, millimetres. 26 MB unzipped |
| [`../ros2/sprigbot_description/meshes/visual/`](../ros2/sprigbot_description/meshes/visual/) | STL meshes per part group, in the robot's ROS frame, in metres |

The STEP files are zipped to keep the repository small; unzip them before opening them in your CAD program.

In the assembly file, front is −X, up is +Y and left is +Z. Where it differs from the real robot, the measurements win:

| In the assembly file | Real robot | Used in the ROS 2 model |
| --- | --- | --- |
| Left motor group 4 mm lower than the right (a mating error) | Both motors level | Left motor raised 4 mm |
| Generic 28.6 × 8.6 mm wheels, 72.1 mm apart | 33.28 × 7 mm wheels, 80 mm apart | Measured wheels and spacing |
| Generic caster with an 8 mm ball | 15 mm ball | 15 mm ball, simplified housing |
| VL53L0X breakout flat on the PCB | On its header pins, window 16.8 mm above the PCB underside | Position from the PCB file |

Line sensor positions come from the PCB design: 15.5 mm apart, with the outer pair 5.0 mm closer to the axle. Hand measurements gave 16 mm and 3.5 mm.

## Mass budget

The total is measured; the part masses are typical values for these parts. The robot model uses this budget for its centre of mass and inertias.

| Part | Mass |
| --- | --- |
| 18650 cell | 46 g |
| Two gearmotors with brackets | 21 g |
| PCB | 17 g |
| Caster: 15 mm steel ball and housing | 16.9 g |
| Battery holder | 6 g |
| Sprig-C3 | 5 g |
| Wheels | 2 × 3.5 g |
| Connectors, sensors, LEDs, small parts | 7 g |
| Wires, solder, screws (the rest) | 8.1 g |
| **Total** | **134 g** |

To check the centre of mass, rest the robot level with only the caster ball on a kitchen scale. The estimate predicts about 71 g there.

## Still to add

- [ ] Schematic: a PDF export and the EasyEDA source, in [`schematics/`](schematics/)
- [ ] Fabrication files: Gerbers, bill of materials with part numbers, pick-and-place
- [ ] Part numbers for U2, U3, U7, L1 and D1, and the functions of CN1 and S1–S4
- [ ] Photos of the assembled robot, in [`photos/`](photos/)
