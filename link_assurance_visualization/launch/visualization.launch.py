from launch import LaunchDescription
from launch_ros.actions import Node


def generate_launch_description() -> LaunchDescription:
    return LaunchDescription([
        Node(
            package="link_assurance_visualization",
            executable="link_assurance_summary",
            name="link_assurance_summary",
            output="screen",
            parameters=[{"publish_period_ms": 500}],
        )
    ])
