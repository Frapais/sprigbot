/*
 * =====================================================================
 *  SprigBot - micro-ROS firmware
 *  Board : Sprig-C3 (ESP32-C3), Arduino core "esp32" 3.3.13
 *  ROS 2 : Jazzy Jalisco, via the micro-ROS Agent on your PC
 *  Link  : WiFi, using SprigLink (the PC dials the robot - see sprig_link.h)
 * =====================================================================
 *
 *  ROS 2 interface (node "sprigbot" - set ROBOT_NAME in config.h)
 *    subscribes  /cmd_vel        geometry_msgs/msg/Twist
 *                                linear.x [m/s] forward, angular.z [rad/s] left
 *                /headlights     std_msgs/msg/UInt8   0 = off, 1..100 = brightness %
 *    publishes   /range          sensor_msgs/msg/Range          VL53L0X, metres, ~20 Hz
 *                /line_sensors   std_msgs/msg/UInt16MultiArray  5 raw ADC values 0..4095,
 *                                                               left -> right, 20 Hz
 *                /battery_state  sensor_msgs/msg/BatteryState   MAX17048, 1 Hz
 *    The three sensor topics use "best effort" QoS (standard for sensor data).
 *
 *  Safety (always active, even with ROS 2 stopped)
 *    - Motors stop if no /cmd_vel arrives for CMD_TIMEOUT_MS.
 *    - Motors stop when WiFi or the PC link drops.
 *    - Forward motion is blocked closer than COLLISION_GUARD_MM to an obstacle.
 *    - Headlights double-blink when the battery is low.
 *
 *  Arduino IDE settings (Tools menu)
 *    Board            : esp32 > ESP32C3 Dev Module
 *    USB CDC On Boot  : Enabled       (GPIO20/21 drive the multiplexer)
 *    Partition Scheme : Huge APP (3MB No OTA/1MB SPIFFS)
 *    Everything else  : defaults
 *
 *  Libraries
 *    micro_ros_arduino  - the ESP32-C3 build in firmware/libraries/ (Add .ZIP Library)
 *    VL53L0X by Pololu  - Library Manager, version 1.3.1
 */

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <VL53L0X.h>
#include <math.h>
#include "esp_arduino_version.h"

#include <micro_ros_arduino.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <rmw_microros/rmw_microros.h>
#include <geometry_msgs/msg/twist.h>
#include <std_msgs/msg/u_int8.h>
#include <std_msgs/msg/u_int16_multi_array.h>
#include <sensor_msgs/msg/range.h>
#include <sensor_msgs/msg/battery_state.h>

#include "config.h"
#include "sprig_link.h"

// ---------------------- Build environment checks ----------------------
#if !defined(CONFIG_IDF_TARGET_ESP32C3)
#error "Select Tools > Board > esp32 > ESP32C3 Dev Module."
#endif
#if ESP_ARDUINO_VERSION < ESP_ARDUINO_VERSION_VAL(3, 3, 0) || ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(3, 4, 0)
#error "Install 'esp32 by Espressif Systems' version 3.3.13 in Boards Manager. The micro-ROS library in firmware/libraries/ is built for core 3.3.x."
#endif
#if !ARDUINO_USB_CDC_ON_BOOT
#error "Set Tools > USB CDC On Boot > Enabled. GPIO20/21 (mux S1/S2) are the UART0 pins, so Serial must use the USB port."
#endif

// ============================== MOTORS ==============================
struct Motor {
  uint8_t pinA, pinB;
  bool invert;
};
static const Motor motorL = {PIN_A_L, PIN_B_L, INVERT_LEFT != 0};
static const Motor motorR = {PIN_A_R, PIN_B_R, INVERT_RIGHT != 0};
static const uint8_t PWM_BITS = 8;
static const int PWM_MAX = 255;

static void motorAttach(const Motor &m) {
  ledcAttach(m.pinA, MOTOR_PWM_HZ, PWM_BITS);
  ledcAttach(m.pinB, MOTOR_PWM_HZ, PWM_BITS);
  ledcWrite(m.pinA, 0);
  ledcWrite(m.pinB, 0);
}

// cmd: -1.0 (full reverse) .. +1.0 (full forward)
static void motorSet(const Motor &m, float cmd) {
  if (m.invert) cmd = -cmd;
  if (fabsf(cmd) < 0.01f) {                         // coast
    ledcWrite(m.pinA, 0);
    ledcWrite(m.pinB, 0);
    return;
  }
  float mag = fminf(fabsf(cmd), 1.0f);
  int duty = MIN_PWM + (int)lroundf(mag * (PWM_MAX - MIN_PWM));
  if (cmd > 0) { ledcWrite(m.pinB, 0); ledcWrite(m.pinA, duty); }
  else         { ledcWrite(m.pinA, 0); ledcWrite(m.pinB, duty); }
}

static void stopMotors() {
  motorSet(motorL, 0);
  motorSet(motorR, 0);
}

// ============================ LINE SENSORS ==========================
static const uint8_t SENSOR_CH[] = SENSOR_CHANNELS;
static const uint8_t NUM_SENSORS = sizeof(SENSOR_CH) / sizeof(SENSOR_CH[0]);
static uint16_t lineRaw[NUM_SENSORS];

static uint16_t readMuxChannel(uint8_t ch) {
  digitalWrite(PIN_S0, ch & 1);
  digitalWrite(PIN_S1, (ch >> 1) & 1);
  digitalWrite(PIN_S2, (ch >> 2) & 1);
  delayMicroseconds(20);                            // let the mux output settle
  uint32_t sum = 0;
  for (int i = 0; i < 4; i++) sum += analogRead(PIN_MUX_SIG);
  return (uint16_t)(sum / 4);
}

static void readLineSensors() {
  for (uint8_t i = 0; i < NUM_SENSORS; i++) lineRaw[i] = readMuxChannel(SENSOR_CH[i]);
}

// ============================ DISTANCE (ToF) ========================
static VL53L0X tof;
static bool     tofOk = false;
static bool     tofFresh = false;
static int      tofMM = -1;                         // -1 = no valid reading yet / out of range

static bool initTof() {
  tof.setBus(&Wire);
  tof.setTimeout(50);
  if (!tof.init()) return false;
  tof.setMeasurementTimingBudget(33000);            // ~30 readings per second
  tof.startContinuous(0);
  return true;
}

// Non-blocking: only reads when the sensor says a new measurement is ready.
static void serviceTof() {
  if (!tofOk) return;
  if ((tof.readReg(VL53L0X::RESULT_INTERRUPT_STATUS) & 0x07) == 0) return;
  uint16_t mm = tof.readRangeContinuousMillimeters();
  if (tof.timeoutOccurred() || mm == 65535) return;
  tofMM = (mm >= 8190 || mm > TOF_MAX_MM) ? -1 : (int)mm;
  tofFresh = true;
}

// ============================ BATTERY (MAX17048) ====================
static const uint8_t MAX17048_ADDR = 0x36;
static bool  batOk = false;
static float batVolts = NAN, batPct = NAN, batRate = 0;   // rate in %/hour

static bool max17048Read(uint8_t reg, uint16_t &val) {
  Wire.beginTransmission(MAX17048_ADDR);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)MAX17048_ADDR, 2) != 2) return false;
  val = ((uint16_t)Wire.read() << 8) | Wire.read();
  return true;
}

static void readBattery() {
  uint16_t v, s, c;
  batOk = max17048Read(0x02, v) && max17048Read(0x04, s) && max17048Read(0x16, c);
  if (!batOk) return;
  batVolts = v * 78.125e-6f;                        // VCELL: 78.125 uV per bit
  batPct   = s / 256.0f;                            // SOC:   1/256 % per bit
  batRate  = (int16_t)c * 0.208f;                   // CRATE: 0.208 %/hour per bit
}

static bool batteryCharging() { return batOk && batRate > 5.0f; }

// ============================ HEADLIGHTS ============================
static uint8_t lightLevel = 0;                      // 0..100 %, set by /headlights
static bool    lowBattery = false;

static void serviceLights(uint32_t now) {
  if (batOk) {
    if (!lowBattery && batPct < LOW_BAT_PCT) lowBattery = true;
    if (lowBattery && batPct > LOW_BAT_CLEAR_PCT) lowBattery = false;
  }
  int duty;
  if (lowBattery && !batteryCharging()) {
    uint32_t t = now % 1200;                        // double blink every 1.2 s
    bool on = (t < 100) || (t >= 200 && t < 300);
    duty = on ? 255 : 0;
  } else {
    duty = (lightLevel * 255) / 100;
  }
  ledcWrite(PIN_LIGHTS, duty);
}

// ============================ DRIVE ================================
static float    cmdLinear = 0, cmdAngular = 0;      // last /cmd_vel
static uint32_t lastCmdMs = 0;
static bool     haveCmd = false;

static void serviceDrive(bool linkUp) {
  // Read the clock here, not at the top of loop(): a /cmd_vel that arrived during this
  // loop has a newer timestamp than the loop's start, and unsigned "now - lastCmdMs"
  // would wrap to ~49 days and stop the motors at once.
  const uint32_t age = millis() - lastCmdMs;
  if (!linkUp || !haveCmd || age > CMD_TIMEOUT_MS) {
    haveCmd = false;
    stopMotors();
    return;
  }
  float v = cmdLinear, w = cmdAngular;
  if (COLLISION_GUARD_MM > 0 && v > 0 && tofMM >= 0 && tofMM < COLLISION_GUARD_MM) v = 0;

  // Differential drive: wheel speeds in m/s, scaled to -1..1
  float left  = (v - w * WHEEL_BASE_M * 0.5f) / MAX_WHEEL_SPEED_MPS;
  float right = (v + w * WHEEL_BASE_M * 0.5f) / MAX_WHEEL_SPEED_MPS;
  float biggest = fmaxf(1.0f, fmaxf(fabsf(left), fabsf(right)));   // keep the turn shape when saturating
  motorSet(motorL, left / biggest);
  motorSet(motorR, right / biggest);
}

// ============================ micro-ROS ============================
static rcl_allocator_t  allocator;
static rclc_support_t   support;
static rcl_node_t       node;
static rclc_executor_t  executor;
static rcl_subscription_t subCmdVel, subLights;
static rcl_publisher_t  pubRange, pubLine, pubBattery;

static geometry_msgs__msg__Twist          cmdVelMsg;
static std_msgs__msg__UInt8               lightsMsg;
static sensor_msgs__msg__Range            rangeMsg;
static std_msgs__msg__UInt16MultiArray    lineMsg;
static sensor_msgs__msg__BatteryState     batteryMsg;

static rcl_init_options_t initOptions;
static uint32_t cmdCount = 0;

// One fixed micro-ROS client key per robot (from its MAC address). When the robot reconnects,
// the Agent replaces the old session instead of keeping a stale duplicate "/sprigbot" node.
static uint32_t clientKey() {
  uint64_t mac = ESP.getEfuseMac();
  uint32_t key = (uint32_t)(mac ^ (mac >> 32));
  return key ? key : 0x5B1C0001;
}

static char rangeFrame[]   = "tof_link";
static char batteryFrame[] = "base_link";

enum LinkState { WAITING_AGENT, AGENT_AVAILABLE, AGENT_CONNECTED, AGENT_DISCONNECTED };
static LinkState state = WAITING_AGENT;
static uint32_t  lastPingMs = 0, lastSyncMs = 0;
static uint32_t  sessionGeneration = 0;
static uint32_t  lastLinePub = 0, lastRangePub = 0, lastBatPub = 0, lastBatRead = 0, lastLineRead = 0;

static void onCmdVel(const void *msgin) {
  const geometry_msgs__msg__Twist *m = (const geometry_msgs__msg__Twist *)msgin;
  cmdLinear  = (float)m->linear.x;
  cmdAngular = (float)m->angular.z;
  lastCmdMs  = millis();
  haveCmd    = true;
  cmdCount++;
}

static void onHeadlights(const void *msgin) {
  const std_msgs__msg__UInt8 *m = (const std_msgs__msg__UInt8 *)msgin;
  lightLevel = m->data > 100 ? 100 : m->data;
  Serial.printf("[ros] headlights %u%%\n", lightLevel);
}

static void prepareMessages() {
  // /range
  rangeMsg.header.frame_id.data = rangeFrame;
  rangeMsg.header.frame_id.size = strlen(rangeFrame);
  rangeMsg.header.frame_id.capacity = sizeof(rangeFrame);
  rangeMsg.radiation_type = sensor_msgs__msg__Range__INFRARED;
  rangeMsg.field_of_view = 0.44f;                   // VL53L0X: 25 degrees
  rangeMsg.min_range = 0.03f;
  rangeMsg.max_range = TOF_MAX_MM / 1000.0f;

  // /line_sensors (static buffer, no heap)
  lineMsg.data.data = lineRaw;
  lineMsg.data.size = NUM_SENSORS;
  lineMsg.data.capacity = NUM_SENSORS;

  // /battery_state: unmeasured fields are NaN, as the message definition asks
  batteryMsg.header.frame_id.data = batteryFrame;
  batteryMsg.header.frame_id.size = strlen(batteryFrame);
  batteryMsg.header.frame_id.capacity = sizeof(batteryFrame);
  static char emptyText[] = "";
  batteryMsg.location.data = emptyText;      batteryMsg.location.size = 0;      batteryMsg.location.capacity = 1;
  batteryMsg.serial_number.data = emptyText; batteryMsg.serial_number.size = 0; batteryMsg.serial_number.capacity = 1;
  batteryMsg.current = NAN;
  batteryMsg.charge = NAN;
  batteryMsg.capacity = NAN;
  batteryMsg.design_capacity = NAN;
  batteryMsg.temperature = NAN;
  batteryMsg.power_supply_health = sensor_msgs__msg__BatteryState__POWER_SUPPLY_HEALTH_UNKNOWN;
  batteryMsg.power_supply_technology = sensor_msgs__msg__BatteryState__POWER_SUPPLY_TECHNOLOGY_LION;
}

static void stampNow(builtin_interfaces__msg__Time &stamp) {
  int64_t ns = rmw_uros_epoch_synchronized() ? rmw_uros_epoch_nanos() : (int64_t)millis() * 1000000LL;
  stamp.sec = (int32_t)(ns / 1000000000LL);
  stamp.nanosec = (uint32_t)(ns % 1000000000LL);
}

#define RC(fn) do { rcl_ret_t _rc = (fn); if (_rc != RCL_RET_OK) { \
  Serial.printf("[ros] setup step failed (line %d, code %d)\n", __LINE__, (int)_rc); return false; } } while (0)

static bool createEntities() {
  allocator = rcl_get_default_allocator();
  support   = {};
  node      = rcl_get_zero_initialized_node();
  subCmdVel = rcl_get_zero_initialized_subscription();
  subLights = rcl_get_zero_initialized_subscription();
  pubRange  = rcl_get_zero_initialized_publisher();
  pubLine   = rcl_get_zero_initialized_publisher();
  pubBattery = rcl_get_zero_initialized_publisher();
  executor  = rclc_executor_get_zero_initialized_executor();

  initOptions = rcl_get_zero_initialized_init_options();
  RC(rcl_init_options_init(&initOptions, allocator));
  RC(rmw_uros_options_set_client_key(clientKey(), rcl_init_options_get_rmw_init_options(&initOptions)));
  rcl_ret_t initRc = rclc_support_init_with_options(&support, 0, NULL, &initOptions, &allocator);
  rcl_ret_t finiRc = rcl_init_options_fini(&initOptions);   // rcl_init keeps its own copy
  (void)finiRc;
  RC(initRc);
  RC(rclc_node_init_default(&node, ROBOT_NAME, "", &support));

  RC(rclc_subscription_init_best_effort(&subCmdVel, &node,
       ROSIDL_GET_MSG_TYPE_SUPPORT(geometry_msgs, msg, Twist), "cmd_vel"));
  RC(rclc_subscription_init_default(&subLights, &node,
       ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, UInt8), "headlights"));

  RC(rclc_publisher_init_best_effort(&pubRange, &node,
       ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, Range), "range"));
  RC(rclc_publisher_init_best_effort(&pubLine, &node,
       ROSIDL_GET_MSG_TYPE_SUPPORT(std_msgs, msg, UInt16MultiArray), "line_sensors"));
  RC(rclc_publisher_init_best_effort(&pubBattery, &node,
       ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, BatteryState), "battery_state"));

  RC(rclc_executor_init(&executor, &support.context, 2, &allocator));
  RC(rclc_executor_add_subscription(&executor, &subCmdVel, &cmdVelMsg, &onCmdVel, ON_NEW_DATA));
  RC(rclc_executor_add_subscription(&executor, &subLights, &lightsMsg, &onHeadlights, ON_NEW_DATA));

  rmw_uros_sync_session(1000);                      // PC clock, for message timestamps
  lastSyncMs = millis();
  return true;
}

static void destroyEntities() {
  rmw_context_t *rmwContext = rcl_context_get_rmw_context(&support.context);
  if (rmwContext) (void)rmw_uros_set_context_entity_destroy_session_timeout(rmwContext, 0);

  rcl_ret_t rc;
  rc = rcl_subscription_fini(&subCmdVel, &node);
  rc = rcl_subscription_fini(&subLights, &node);
  rc = rcl_publisher_fini(&pubRange, &node);
  rc = rcl_publisher_fini(&pubLine, &node);
  rc = rcl_publisher_fini(&pubBattery, &node);
  rc = rclc_executor_fini(&executor);
  rc = rcl_node_fini(&node);
  rc = rclc_support_fini(&support);
  (void)rc;
}

static void publishSensors(uint32_t now) {
  rcl_ret_t rc;
  if (now - lastLinePub >= LINE_PUB_MS) {
    lastLinePub = now;
    rc = rcl_publish(&pubLine, &lineMsg, NULL);
  }
  if (tofFresh && now - lastRangePub >= RANGE_PUB_MS) {
    lastRangePub = now;
    tofFresh = false;
    stampNow(rangeMsg.header.stamp);
    rangeMsg.range = (tofMM < 0) ? INFINITY : tofMM / 1000.0f;
    rc = rcl_publish(&pubRange, &rangeMsg, NULL);
  }
  if (batOk && now - lastBatPub >= BATTERY_PUB_MS) {
    lastBatPub = now;
    stampNow(batteryMsg.header.stamp);
    batteryMsg.voltage = batVolts;
    batteryMsg.percentage = fminf(fmaxf(batPct / 100.0f, 0.0f), 1.0f);
    batteryMsg.present = true;
    if (batteryCharging())        batteryMsg.power_supply_status = sensor_msgs__msg__BatteryState__POWER_SUPPLY_STATUS_CHARGING;
    else if (batPct >= 99.5f)     batteryMsg.power_supply_status = sensor_msgs__msg__BatteryState__POWER_SUPPLY_STATUS_FULL;
    else                          batteryMsg.power_supply_status = sensor_msgs__msg__BatteryState__POWER_SUPPLY_STATUS_DISCHARGING;
    rc = rcl_publish(&pubBattery, &batteryMsg, NULL);
  }
  (void)rc;
}

static void serviceMicroRos(uint32_t now) {
  switch (state) {
    case WAITING_AGENT:
      sprig_link_poll();                            // answer hellos from the PC link
      if (sprig_link_has_peer() && now - lastPingMs >= 500) {
        lastPingMs = now;
        if (rmw_uros_ping_agent(100, 1) == RMW_RET_OK) state = AGENT_AVAILABLE;
      }
      break;

    case AGENT_AVAILABLE:
      sessionGeneration = sprig_link_peer_generation();
      if (createEntities()) {
        state = AGENT_CONNECTED;
        Serial.println("[ros] connected - node '" ROBOT_NAME "' is live in ROS 2");
      } else {
        destroyEntities();
        state = WAITING_AGENT;
      }
      break;

    case AGENT_CONNECTED:
      if (sprig_link_peer_generation() != sessionGeneration) {   // a new PC link took over
        state = AGENT_DISCONNECTED;
        break;
      }
      if (now - lastPingMs >= 250) {
        lastPingMs = now;
        if (rmw_uros_ping_agent(100, 2) != RMW_RET_OK) { state = AGENT_DISCONNECTED; break; }
      }
      rclc_executor_spin_some(&executor, RCL_MS_TO_NS(5));
      publishSensors(now);
      if (millis() - lastSyncMs >= 60000) { lastSyncMs = millis(); rmw_uros_sync_session(100); }
      break;

    case AGENT_DISCONNECTED:
      stopMotors();
      destroyEntities();
      state = WAITING_AGENT;
      Serial.println("[ros] disconnected - waiting for the PC link");
      break;
  }
}

// ============================ WiFi ================================
static bool wifiWasUp = false;

static void serviceWifi() {
  bool up = WiFi.status() == WL_CONNECTED;
  if (up && !wifiWasUp) {
    Serial.printf("[wifi] connected to \"%s\" - robot address %s\n", WIFI_SSID, WiFi.localIP().toString().c_str());
    sprig_link_begin(LINK_PORT, ROBOT_NAME);
  } else if (!up && wifiWasUp) {
    Serial.println("[wifi] lost - motors stopped, reconnecting...");
  }
  wifiWasUp = up;
}

// ============================ STATUS ==============================
static void printStatus(uint32_t now) {
  static uint32_t last = 0;
  if (now - last < 5000) return;
  last = now;
  const char *st = state == AGENT_CONNECTED ? "ROS connected" : !wifiWasUp ? "no WiFi" :
                   sprig_link_has_peer() ? "waiting for Agent" : "waiting for PC link";
  char range[24], bat[16];
  if (!tofOk)          snprintf(range, sizeof(range), "sensor missing");
  else if (tofMM < 0)  snprintf(range, sizeof(range), "nothing within 2 m");
  else                 snprintf(range, sizeof(range), "%d mm", tofMM);
  if (batOk) snprintf(bat, sizeof(bat), "%.0f %%", batPct);
  else       snprintf(bat, sizeof(bat), "gauge missing");
  Serial.printf("[status] %s | cmd_vel received: %lu | range: %s | battery: %s\n",
                st, (unsigned long)cmdCount, range, bat);
}

// ============================ SETUP / LOOP ========================
void setup() {
  // Motors first, so they are stopped as early as possible
  motorAttach(motorL);
  motorAttach(motorR);
  ledcAttach(PIN_LIGHTS, 5000, 8);
  ledcWrite(PIN_LIGHTS, 0);

  Serial.begin(115200);
  uint32_t t0 = millis();
  while (!Serial && millis() - t0 < 2000) delay(10);   // wait up to 2 s for the Serial Monitor

  pinMode(PIN_S0, OUTPUT);
  pinMode(PIN_S1, OUTPUT);
  pinMode(PIN_S2, OUTPUT);
  analogReadResolution(12);

  Wire.begin(PIN_SDA, PIN_SCL);
  Wire.setClock(400000);
  tofOk = initTof();
  readBattery();

  Serial.println();
  Serial.println("=== SprigBot micro-ROS (" ROBOT_NAME ") ===");
  Serial.printf("VL53L0X  : %s\n", tofOk ? "OK" : "NOT FOUND - /range will not be published");
  Serial.printf("MAX17048 : %s\n", batOk ? "OK" : "NOT FOUND - /battery_state will not be published");

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(ROBOT_NAME);
  WiFi.setSleep(false);                             // lower, steadier latency
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
#if WIFI_LOW_TX_POWER
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
#endif
  Serial.printf("[wifi] joining \"%s\"...\n", WIFI_SSID);

  prepareMessages();
  sprig_link_set_microros_transport();
}

void loop() {
  const uint32_t now = millis();

  serviceWifi();

  if (now - lastLineRead >= 10) { lastLineRead = now; readLineSensors(); }
  serviceTof();
  if (now - lastBatRead >= 1000) { lastBatRead = now; readBattery(); }

  if (wifiWasUp) {
    serviceMicroRos(now);
  } else if (state == AGENT_CONNECTED) {
    state = AGENT_DISCONNECTED;
    serviceMicroRos(now);
  }

  serviceDrive(state == AGENT_CONNECTED);
  serviceLights(now);
  printStatus(now);
}
