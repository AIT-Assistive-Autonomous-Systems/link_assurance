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

from pathlib import Path
import time
import unittest

from ament_index_python.packages import get_package_share_directory
from launch import LaunchDescription
from launch.actions import IncludeLaunchDescription, TimerAction
from launch.launch_description_sources import PythonLaunchDescriptionSource
from launch_ros.actions import Node
import launch_testing
import launch_testing.actions
import launch_testing.asserts
from link_assurance_msgs.msg import AgentTelemetry, HealthSnapshot, LinkHealth, LinkQualitySummary
import rclpy


TIMEOUT_SEC = 30.0
ZENOH_ROUTER_PROCESS = None


def generate_test_description():
    global ZENOH_ROUTER_PROCESS

    bringup_share = Path(get_package_share_directory('link_assurance_bringup'))
    demo_launch = bringup_share / 'launch' / 'demo_agents.launch.py'

    ZENOH_ROUTER_PROCESS = Node(
        package='rmw_zenoh_cpp',
        executable='rmw_zenohd',
        name='rmw_zenohd_test_router',
        output='screen',
    )

    return LaunchDescription(
        [
            ZENOH_ROUTER_PROCESS,
            IncludeLaunchDescription(
                PythonLaunchDescriptionSource(str(demo_launch)),
                launch_arguments={'agent_count': '2'}.items(),
            ),
            TimerAction(period=2.0, actions=[launch_testing.actions.ReadyToTest()]),
        ]
    )


class TestDemoAgentsTwoLaunch(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        rclpy.init()

    @classmethod
    def tearDownClass(cls):
        rclpy.shutdown()

    def setUp(self):
        self.node = rclpy.create_node('test_demo_agents_two_launch')

    def tearDown(self):
        self.node.destroy_node()

    def _wait_for_message(self, topic, msg_type, timeout_sec=TIMEOUT_SEC):
        received = []
        subscription = self.node.create_subscription(
            msg_type,
            topic,
            lambda msg: received.append(msg),
            20,
        )
        try:
            end = time.time() + timeout_sec
            while time.time() < end and not received:
                rclpy.spin_once(self.node, timeout_sec=0.2)
            self.assertTrue(received, f'timeout waiting for topic: {topic}')
            return received[-1]
        finally:
            self.node.destroy_subscription(subscription)

    def _wait_for_message_matching(self, topic, msg_type, predicate, timeout_sec=TIMEOUT_SEC):
        received = []
        subscription = self.node.create_subscription(
            msg_type,
            topic,
            lambda msg: received.append(msg),
            20,
        )
        try:
            end = time.time() + timeout_sec
            while time.time() < end:
                rclpy.spin_once(self.node, timeout_sec=0.2)
                if received and predicate(received[-1]):
                    return received[-1]
            self.fail(f'timeout waiting for expected message content on topic: {topic}')
        finally:
            self.node.destroy_subscription(subscription)

    def test_health_is_published_for_both_agents(self):
        agent_1 = self._wait_for_message('/link_assurance/agents/agent_1/health', LinkHealth)
        agent_2 = self._wait_for_message('/link_assurance/agents/agent_2/health', LinkHealth)
        self.assertEqual(agent_1.header.frame_id, 'agent_1')
        self.assertEqual(agent_2.header.frame_id, 'agent_2')

    def test_telemetry_is_published_for_both_agents(self):
        agent_1 = self._wait_for_message(
            '/link_assurance/agents/agent_1/telemetry',
            AgentTelemetry,
        )
        agent_2 = self._wait_for_message(
            '/link_assurance/agents/agent_2/telemetry',
            AgentTelemetry,
        )
        self.assertEqual(agent_1.header.frame_id, 'agent_1')
        self.assertEqual(agent_2.header.frame_id, 'agent_2')

    def test_snapshot_contains_both_agent_ids(self):
        msg = self._wait_for_message_matching(
            '/link_assurance/health_snapshot',
            HealthSnapshot,
            lambda m: {'agent_1', 'agent_2'}.issubset({h.header.frame_id for h in m.health}),
        )
        agent_node_ids = [h.header.frame_id for h in msg.health]
        self.assertIn('agent_1', agent_node_ids)
        self.assertIn('agent_2', agent_node_ids)
        self.assertEqual(msg.header.frame_id, 'station')

    def test_summary_reports_two_agent_configuration(self):
        msg = self._wait_for_message_matching(
            '/link_assurance/link_quality_summary',
            LinkQualitySummary,
            lambda m: m.agent_count_configured == 2 and m.agent_count_reporting >= 1,
        )
        self.assertEqual(msg.header.frame_id, 'station')
        self.assertEqual(msg.agent_count_configured, 2)
        self.assertGreaterEqual(msg.agent_count_reporting, 1)


@launch_testing.post_shutdown_test()
class TestDemoAgentsTwoLaunchShutdown(unittest.TestCase):

    def test_exit_codes(self, proc_info):
        launch_testing.asserts.assertExitCodes(
            proc_info,
            process='link_assurance_station_node',
            allowable_exit_codes=[0, -2],
            strict_proc_matching=False,
        )
        launch_testing.asserts.assertExitCodes(
            proc_info,
            process='link_assurance_agent_node',
            allowable_exit_codes=[0, -2],
            strict_proc_matching=False,
        )
        launch_testing.asserts.assertExitCodes(
            proc_info,
            process='link_assurance_summary',
            allowable_exit_codes=[0, -2],
            strict_proc_matching=False,
        )
        launch_testing.asserts.assertExitCodes(
            proc_info,
            process=ZENOH_ROUTER_PROCESS,
            allowable_exit_codes=[0, 1, -2],
        )
