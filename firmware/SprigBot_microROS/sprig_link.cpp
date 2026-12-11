// SprigLink - micro-ROS transport where the PC dials the robot.
// See sprig_link.h for how it works.
#include "sprig_link.h"

#include <WiFi.h>
#include <WiFiUdp.h>
#include <string.h>
#include <micro_ros_arduino.h>

// Control packets: 8-byte magic, one type byte, then the robot name.
//   PC  -> robot : "SPRIGLNK" 'H' <name>   (hello)
//   robot -> PC  : "SPRIGLNK" 'A' <name>   (answer)
static const uint8_t MAGIC[8] = {'S', 'P', 'R', 'I', 'G', 'L', 'N', 'K'};
static const size_t  CTRL_MAX = 64;

static WiFiUDP   s_udp;
static bool      s_open = false;
static uint16_t  s_port = 8888;
static char      s_name[32] = "sprigbot";

static bool      s_have_peer = false;
static IPAddress s_peer_ip;
static uint16_t  s_peer_port = 0;
static uint32_t  s_generation = 0;
static uint32_t  s_last_rx_ms = 0;

static bool is_ctrl(const uint8_t *b, size_t n) {
  return n >= 9 && memcmp(b, MAGIC, sizeof(MAGIC)) == 0;
}

// A hello for this robot: remember who sent it and answer.
static void handle_ctrl(const uint8_t *b, size_t n, const IPAddress &ip, uint16_t port) {
  if (b[8] != 'H') return;
  const size_t name_len = n - 9;
  if (name_len != strlen(s_name) || memcmp(b + 9, s_name, name_len) != 0) return;  // another robot's hello

  if (!s_have_peer || ip != s_peer_ip || port != s_peer_port) {
    s_peer_ip = ip;
    s_peer_port = port;
    s_have_peer = true;
    s_generation++;
    Serial.printf("[link] PC link at %s:%u\n", ip.toString().c_str(), port);
  }
  s_last_rx_ms = millis();

  s_udp.beginPacket(ip, port);
  s_udp.write(MAGIC, sizeof(MAGIC));
  s_udp.write((uint8_t)'A');
  s_udp.write((const uint8_t *)s_name, strlen(s_name));
  s_udp.endPacket();
}

void sprig_link_begin(uint16_t port, const char *robot_name) {
  s_port = port;
  strncpy(s_name, robot_name, sizeof(s_name) - 1);
  s_name[sizeof(s_name) - 1] = '\0';
  if (!s_open) {
    s_open = s_udp.begin(s_port) == 1;
    if (!s_open) Serial.println("[link] could not open UDP port");
  }
}

void sprig_link_poll() {
  if (!s_open) return;
  uint8_t buf[CTRL_MAX];
  for (int i = 0; i < 8; i++) {                 // at most 8 queued packets per call
    int size = s_udp.parsePacket();
    if (size <= 0) return;
    IPAddress ip = s_udp.remoteIP();
    uint16_t port = s_udp.remotePort();
    int n = s_udp.read(buf, sizeof(buf));
    s_udp.clear();                              // drop any unread rest, or parsePacket() stays blocked
    if (n > 0 && n == size && is_ctrl(buf, (size_t)n)) handle_ctrl(buf, (size_t)n, ip, port);
    // anything else arriving outside a session is stale and dropped
  }
}

bool      sprig_link_has_peer()        { return s_have_peer; }
IPAddress sprig_link_peer_ip()         { return s_peer_ip; }
uint32_t  sprig_link_peer_generation() { return s_generation; }
uint32_t  sprig_link_ms_since_heard()  { return millis() - s_last_rx_ms; }

// ------------------- micro-ROS custom transport ----------------------
// The socket stays open for the whole run: micro-ROS opens and closes
// the transport around every ping, and hellos must not be missed.
extern "C" {

static bool link_open(struct uxrCustomTransport *transport) {
  (void)transport;
  if (!s_open) sprig_link_begin(s_port, s_name);
  return s_open;
}

static bool link_close(struct uxrCustomTransport *transport) {
  (void)transport;
  return true;
}

static size_t link_write(struct uxrCustomTransport *transport, const uint8_t *buf, size_t len, uint8_t *err) {
  (void)transport;
  if (!s_open || !s_have_peer) { *err = 1; return 0; }
  if (!s_udp.beginPacket(s_peer_ip, s_peer_port)) { *err = 1; return 0; }
  size_t sent = s_udp.write(buf, len);
  if (!s_udp.endPacket()) { *err = 1; return 0; }
  return sent;
}

static size_t link_read(struct uxrCustomTransport *transport, uint8_t *buf, size_t len, int timeout, uint8_t *err) {
  (void)transport;
  if (!s_open) { *err = 1; return 0; }
  const uint32_t start = millis();
  for (;;) {
    int size = s_udp.parsePacket();
    if (size > 0) {
      IPAddress ip = s_udp.remoteIP();
      uint16_t port = s_udp.remotePort();
      int n = s_udp.read(buf, len);
      if (size > (int)len) { s_udp.clear(); n = 0; }   // larger than micro-ROS can take: drop it
      if (n > 0) {
        if (is_ctrl(buf, (size_t)n)) {
          handle_ctrl(buf, (size_t)n, ip, port);
        } else if (s_have_peer && ip == s_peer_ip && port == s_peer_port) {
          s_last_rx_ms = millis();
          return (size_t)n;                     // a micro-ROS packet from the agent
        }
      }
    }
    if ((int32_t)(millis() - start) >= timeout) return 0;
    if (size <= 0) delay(1);                    // nothing queued: let WiFi run
  }
}

}  // extern "C"

void sprig_link_set_microros_transport() {
  rmw_uros_set_custom_transport(
    false,          // UDP-style: one micro-ROS message per packet, no framing
    NULL,
    link_open,
    link_close,
    link_write,
    link_read);
}
