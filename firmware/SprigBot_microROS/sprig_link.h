#pragma once
// =====================================================================
//  SprigLink - micro-ROS transport where the PC dials the robot
// =====================================================================
//  Normal micro-ROS WiFi has the robot send packets *to* the PC, so the
//  PC must accept incoming network traffic (firewall rules, port
//  forwarding into WSL...). SprigLink turns that around:
//
//    1. The robot listens on UDP port LINK_PORT.
//    2. The PC link program (sprigbot_link.py) sends a small "hello"
//       carrying the robot's name, twice a second.
//    3. The robot answers, and from then on sends its micro-ROS packets
//       back to the address the hello came from.
//
//  Every packet the PC receives is therefore a reply to something the PC
//  sent first, which Windows and WSL allow by default. Nothing on the PC
//  has to be opened up.
//
//  The micro-ROS packets themselves are the standard XRCE-DDS packets of
//  the UDP transport; the PC link forwards them unchanged to a normal
//  micro-ROS Agent ("udp4" mode) running on the same PC.
// =====================================================================
#include <Arduino.h>
#include <IPAddress.h>

// Open the UDP socket. Call once WiFi is connected (safe to call again).
void sprig_link_begin(uint16_t port, const char *robot_name);

// Register SprigLink as the micro-ROS transport (call once, in setup()).
void sprig_link_set_microros_transport();

// Handle pending hello packets while no micro-ROS session is running.
// Do NOT call this while a session is active (it would drop its packets).
void sprig_link_poll();

// True once a PC link has said hello.
bool sprig_link_has_peer();
IPAddress sprig_link_peer_ip();

// Increments every time a different PC link (new address/port) takes
// over. The sketch uses it to restart its micro-ROS session cleanly.
uint32_t sprig_link_peer_generation();

// Milliseconds since anything was last received from the PC link.
uint32_t sprig_link_ms_since_heard();
