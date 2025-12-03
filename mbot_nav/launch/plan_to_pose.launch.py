from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument
from launch.substitutions import LaunchConfiguration, PathJoinSubstitution
from launch_ros.actions import Node
from launch.actions import IncludeLaunchDescription
from launch.launch_description_sources import PythonLaunchDescriptionSource
import os

def generate_launch_description():


    bringup_launch_path = os.path.join(
        get_package_share_directory('mbot_bringup'), 
        'launch',
        'mbot_bringup.launch.py'
    )

    nav_launch_path = os.path.join(
        get_package_share_directory('mbot_nav'), 
        'launch',
        'path_planning.launch.py',
    )

    odom_node = Node(
        package='mbot_setpoint',
        executable='odom',
        name='odom_node',
        output='screen'
    )

    localization_node = Node(
        package='mbot_localization',
        executable='localization_node',
        name='localization_node',
        output='screen'
    )

    moton_controller = Node(
        package='mbot_nav',
        executable='motion_controller_diff',
        name='motion_controller',
        output='screen'
    )

    exploration_node = Node(
        package='mbot_nav',
        executable='exploration_node',
        name='exploration_node',
        output='screen'
    )


    return LaunchDescription([
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(bringup_launch_path)
        ),
        odom_node,
        localization_node,
        DeclareLaunchArgument(
            'map_name',
            default_value = 'testMap',
            description = 'Map to load'),
        IncludeLaunchDescription(
            PythonLaunchDescriptionSource(nav_launch_path),
            launch_arguments = {'map_name': 'testMap'}.items()
        ),
        moton_controller,
    ])