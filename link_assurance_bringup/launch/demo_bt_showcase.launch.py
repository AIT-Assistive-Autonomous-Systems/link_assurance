# Copyright 2026 Marco Wallner
#
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

"""
Launch the standard demo plus the BT showcase node.

Composes:
  - link_assurance_station
  - link_assurance_agent (× agent_count)
  - link_assurance_visualization (summary node)
  - bt_showcase_node (new – ticks the link-aware BT and logs transitions)
"""

from pathlib import Path

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import DeclareLaunchArgument, OpaqueFunction
from launch.substitutions import LaunchConfiguration
from launch_ros.actions import Node


def _build_nodes(context, bringup_share: Path):
    try:
        agent_count = int(LaunchConfiguration('agent_count').perform(context))
    except ValueError as exc:
        raise RuntimeError('agent_count must be an integer >= 1') from exc

    if agent_count < 1:
        raise RuntimeError('agent_count must be >= 1')

    agent_ids = [f'agent_{index}' for index in range(1, agent_count + 1)]

    actions = [
        Node(
            package='link_assurance_station',
            executable='link_assurance_station_node',
            name='link_assurance_station',
            output='screen',
            parameters=[
                str(bringup_share / 'config' / 'station_one_agent.yaml'),
                {'agent_ids': agent_ids},
            ],
        )
    ]

    for index, agent_id in enumerate(agent_ids, start=1):
        actions.append(
            Node(
                package='link_assurance_agent',
                executable='link_assurance_agent_node',
                name=agent_id,
                namespace=f'/link_assurance/agents/{agent_id}',
                output='screen',
                parameters=[
                    str(bringup_share / 'config' / 'agent_default.yaml'),
                ],
            )
        )

    actions.append(
        Node(
            package='link_assurance_visualization',
            executable='link_assurance_summary',
            name='link_assurance_summary',
            output='screen',
        )
    )

    # BT showcase runner
    actions.append(
        Node(
            package='link_assurance_bt',
            executable='bt_showcase_node',
            name='bt_showcase_node',
            output='screen',
            parameters=[
                str(bringup_share / 'config' / 'bt_showcase.yaml'),
            ],
        )
    )

    return actions


def generate_launch_description() -> LaunchDescription:
    bringup_share = Path(get_package_share_directory('link_assurance_bringup'))

    return LaunchDescription(
        [
            DeclareLaunchArgument(
                'agent_count',
                default_value='1',
                description='Number of agents to launch',
            ),
            OpaqueFunction(
                function=lambda context: _build_nodes(context, bringup_share)),
        ]
    )
