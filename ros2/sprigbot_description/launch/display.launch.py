"""View the SprigBot model in RViz.

    ros2 launch sprigbot_description display.launch.py              # model + sliders for the wheels
    ros2 launch sprigbot_description display.launch.py gui:=false   # model only

With the real robot connected (micro-ROS Agent + SprigBot link running), RViz also shows the
distance sensor's /range reading as a cone in front of the robot.
"""
import os

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.conditions import IfCondition, UnlessCondition
from launch.substitutions import Command, LaunchConfiguration
from launch_ros.actions import Node
from launch_ros.parameter_descriptions import ParameterValue


def generate_launch_description():
    share = get_package_share_directory('sprigbot_description')
    xacro_file = os.path.join(share, 'urdf', 'sprigbot.urdf.xacro')
    rviz_file = os.path.join(share, 'rviz', 'sprigbot.rviz')

    gui = LaunchConfiguration('gui')
    robot_description = ParameterValue(Command(['xacro ', xacro_file]), value_type=str)

    return LaunchDescription([
        DeclareLaunchArgument('gui', default_value='true',
                              description='Show sliders to turn the wheels'),
        Node(package='robot_state_publisher', executable='robot_state_publisher',
             parameters=[{'robot_description': robot_description}]),
        Node(package='joint_state_publisher_gui', executable='joint_state_publisher_gui',
             condition=IfCondition(gui)),
        Node(package='joint_state_publisher', executable='joint_state_publisher',
             condition=UnlessCondition(gui)),
        Node(package='rviz2', executable='rviz2', arguments=['-d', rviz_file]),
    ])
