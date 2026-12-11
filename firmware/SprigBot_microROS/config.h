#pragma once
// =====================================================================
//  SprigBot settings - this is the only file you normally need to edit
// =====================================================================

// ------------------------------ WiFi ---------------------------------
// Your home WiFi (2.4 GHz - the ESP32-C3 cannot join 5 GHz networks).
#define WIFI_SSID          "YourWiFiName"
#define WIFI_PASSWORD      "YourWiFiPassword"

// Set to 1 if the robot struggles to join WiFi (common fix on small
// ESP32-C3 boards whose antenna is detuned by nearby parts).
#define WIFI_LOW_TX_POWER  0

// ------------------------- Robot identity ----------------------------
// ROS node name, and the name the PC link uses to find this robot.
// Lowercase letters, digits and underscores only.
#define ROBOT_NAME         "sprigbot"

// UDP port the robot listens on for the PC link. Leave as is unless you
// also change it in the PC link (sprigbot_link.py --robot-port).
#define LINK_PORT          8888

// ------------------------------ Pins ---------------------------------
// Motors: one 2-input H-bridge per motor (DRV8833 / L9110S / MX1508 style)
#define PIN_A_L            4
#define PIN_B_L            5
#define PIN_A_R            6
#define PIN_B_R            7

// 74HC4051 multiplexer for the 5 line sensors
#define PIN_S0             8        // strapping pin: fine as an output after boot
#define PIN_S1             20       // UART0 RX pin - this is why USB CDC On Boot must be Enabled
#define PIN_S2             21       // UART0 TX pin
#define PIN_MUX_SIG        0        // <<< GPIO wired to the 74HC4051 Z/COM pin (0 or 1). Use the
                                    //     value that worked in your hardware test sketch.
#define SENSOR_CHANNELS    {0, 1, 2, 3, 4}   // mux channel of each sensor, LEFT -> RIGHT

// I2C bus: VL53L0X distance sensor + the Sprig-C3's on-board MAX17048 fuel gauge
#define PIN_SDA            2
#define PIN_SCL            3

// Headlight MOSFET gate. GPIO9 is also the BOOT pin: the lights flash
// briefly at power-on, and you should not press BOOT while they are on.
#define PIN_LIGHTS         9

// -------------------------- Drive tuning -----------------------------
// Distance between the centres of the two wheels, in metres.
#define WHEEL_BASE_M         0.080f

// Wheel speed at full power, in m/s. A /cmd_vel of this speed drives the
// wheels at 100 % PWM. 0.070 = 40.4 rpm x pi x 33.28 mm wheels (SprigBot's
// gearmotors at 3.7 V). Measure your own: docs/5-experiment.md.
#define MAX_WHEEL_SPEED_MPS  0.070f

// PWM value (0-255) where the wheels just start to turn (the "deadband"
// you found with the hardware test sketch).
#define MIN_PWM              50

// Set to 1 if a wheel turns backwards when the robot should drive forward.
#define INVERT_LEFT          0
#define INVERT_RIGHT         0

// PWM frequency for the motors. 20 kHz is silent; try 1000-5000 if the
// motors are weak at low speed.
#define MOTOR_PWM_HZ         20000

// --------------------------- Safety ----------------------------------
// Stop if no /cmd_vel arrives for this long (milliseconds).
#define CMD_TIMEOUT_MS       1000

// Block forward motion when the distance sensor sees something closer
// than this (millimetres). Turning and reversing still work. 0 = off.
#define COLLISION_GUARD_MM   120

// Headlights double-blink below this battery level (%), until it is back
// above LOW_BAT_CLEAR_PCT. Paused while charging.
#define LOW_BAT_PCT          10.0f
#define LOW_BAT_CLEAR_PCT    12.0f

// --------------------------- Publishing ------------------------------
#define LINE_PUB_MS          50     // /line_sensors every 50 ms (20 Hz)
#define RANGE_PUB_MS         50     // /range at most every 50 ms (20 Hz)
#define BATTERY_PUB_MS       1000   // /battery_state every second (1 Hz)
#define TOF_MAX_MM           2000   // readings beyond this are published as +inf
