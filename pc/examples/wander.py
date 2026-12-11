#!/usr/bin/env python3
"""SprigBot example: drive forward, turn away from obstacles. Ctrl+C to stop.

Run it in an Ubuntu window while the micro-ROS Agent and the SprigBot link are running:
    python3 ~/sprigbot/pc/examples/wander.py
Change its behaviour without editing the code:
    python3 ~/sprigbot/pc/examples/wander.py --ros-args -p speed:=0.04 -p clearance:=0.3
"""
import math

import rclpy
from geometry_msgs.msg import Twist
from rclpy.node import Node
from rclpy.qos import qos_profile_sensor_data
from sensor_msgs.msg import Range


class Wander(Node):
    def __init__(self):
        super().__init__('sprigbot_wander')
        self.declare_parameter('speed', 0.05)      # forward speed, m/s (SprigBot tops out at 0.07)
        self.declare_parameter('turn', 1.2)        # turning speed, rad/s (top: about 1.75)
        self.declare_parameter('clearance', 0.25)  # turn when something is closer than this, m
        self.range = math.inf
        # The robot publishes sensors as "best effort": subscribe with the sensor-data profile.
        self.create_subscription(Range, 'range', self.on_range, qos_profile_sensor_data)
        self.cmd_pub = self.create_publisher(Twist, 'cmd_vel', 10)
        self.create_timer(0.1, self.step)          # 10 Hz, well inside the robot's 1 s timeout

    def on_range(self, msg):
        self.range = msg.range                     # metres, +inf = nothing within 2 m

    def step(self):
        cmd = Twist()
        if self.range < self.get_parameter('clearance').value:
            cmd.angular.z = self.get_parameter('turn').value
        else:
            cmd.linear.x = self.get_parameter('speed').value
        self.cmd_pub.publish(cmd)


def main():
    rclpy.init()
    node = Wander()
    try:
        rclpy.spin(node)
    except KeyboardInterrupt:
        pass
    finally:
        try:
            node.cmd_pub.publish(Twist())          # ask for a stop; the robot also stops by itself after 1 s
        except Exception:
            pass
        node.destroy_node()
        rclpy.try_shutdown()


if __name__ == '__main__':
    main()
