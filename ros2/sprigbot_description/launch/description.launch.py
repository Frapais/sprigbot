"""Publish the SprigBot model and its fixed frames, without RViz.

Use this alongside the real robot or your own nodes: it provides /robot_description and the TF
tree base_footprint -> base_link -> chassis_link, tof_link, line_sensor_N_link, wheels and caster.
The wheels have no encoders, so their joints are published at 0.

    ros2 launch sprigbot_description description.launch.py
"""
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.substitutions import Command
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    xacro_file = os.path.join(get_package_share_directory('sprigbot_description'),
                              'urdf', 'sprigbot.urdf.xacro')
    robot_description = ParameterValue(Command(['xacro ', xacro_file]), value_type=str)
    return LaunchDescription([
        Node(package='robot_state_publisher', executable='robot_state_publisher',
             parameters=[{'robot_description': robot_description}]),
        Node(package='joint_state_publisher', executable='joint_state_publisher'),
    ])
