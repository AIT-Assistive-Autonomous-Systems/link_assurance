# Copyright 2026 Marco Wallner
#
# Licensed under the Apache License, Version 2.0 (the 'License');
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an 'AS IS' BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.

import json
import unittest

from link_assurance_msgs.msg import AgentTelemetry, LinkHealth, LinkQualitySummary

from link_assurance_visualization.summary_node import LinkAssuranceSummaryNode


class _PublisherCapture:

    def __init__(self):
        self.messages = []

    def publish(self, msg):
        self.messages.append(msg)


class _SummaryNodeLike:

    def __init__(self, latest_station, latest_agent, latest_telemetry, latest_summary):
        self._latest_station = latest_station
        self._latest_agent = latest_agent
        self._latest_agent_telemetry = latest_telemetry
        self._latest_link_quality_summary = latest_summary
        self._summary_pub = _PublisherCapture()

    _serialize_health = staticmethod(LinkAssuranceSummaryNode._serialize_health)
    _serialize_agent_telemetry = staticmethod(LinkAssuranceSummaryNode._serialize_agent_telemetry)
    _serialize_link_quality_summary = staticmethod(
        LinkAssuranceSummaryNode._serialize_link_quality_summary
    )


class SummaryNodeSerializationTest(unittest.TestCase):

    def test_serialize_health_without_data(self):
        payload = LinkAssuranceSummaryNode._serialize_health(None)

        self.assertEqual(payload['node_id'], '')
        self.assertIsNone(payload['external_link_state'])

    def test_serialize_health_with_message(self):
        msg = LinkHealth()
        msg.header.frame_id = 'agent_1'
        msg.external_link_state = LinkHealth.CONNECTED
        msg.station_service_state = LinkHealth.NOT_CONFIGURED
        msg.rtt_ms_outbound = 12.5
        msg.jitter_ms_outbound = 0.8
        msg.missed_probe_count = 3

        payload = LinkAssuranceSummaryNode._serialize_health(msg)

        self.assertEqual(payload['node_id'], 'agent_1')
        self.assertEqual(payload['external_link_state'], LinkHealth.CONNECTED)
        self.assertEqual(payload['rtt_ms_outbound'], 12.5)
        self.assertEqual(payload['jitter_ms_outbound'], 0.8)
        self.assertEqual(payload['missed_probe_count'], 3)

    def test_serialize_link_quality_summary_without_data(self):
        payload = LinkAssuranceSummaryNode._serialize_link_quality_summary(None)

        self.assertEqual(payload['station_id'], '')
        self.assertEqual(payload['agent_count_configured'], 0)
        self.assertEqual(payload['agent_count_reporting'], 0)

    def test_serialize_link_quality_summary_with_message(self):
        msg = LinkQualitySummary()
        msg.station_id = 'station'
        msg.agent_count_configured = 2
        msg.agent_count_reporting = 2
        msg.connected_count = 2
        msg.average_agent_rtt_ms_outbound = 10.0

        payload = LinkAssuranceSummaryNode._serialize_link_quality_summary(msg)

        self.assertEqual(payload['station_id'], 'station')
        self.assertEqual(payload['agent_count_configured'], 2)
        self.assertEqual(payload['agent_count_reporting'], 2)
        self.assertEqual(payload['connected_count'], 2)
        self.assertEqual(payload['average_agent_rtt_ms_outbound'], 10.0)

    def test_serialize_agent_telemetry_with_message(self):
        msg = AgentTelemetry()
        msg.header.frame_id = 'agent_1'
        msg.interface_name = 'wlan0'
        msg.connection_type = 'wifi'
        msg.metrics_valid = True
        msg.wifi_metrics_available = True
        msg.wifi_rssi_dbm = -62.5
        msg.interface_link_rate_mbps = 72.2
        msg.rx_drop_rate_per_sec = 1.25
        msg.cpu_utilization_pct = 35.0

        payload = LinkAssuranceSummaryNode._serialize_agent_telemetry(msg)

        self.assertEqual(payload['node_id'], 'agent_1')
        self.assertEqual(payload['interface_name'], 'wlan0')
        self.assertEqual(payload['connection_type'], 'wifi')
        self.assertEqual(payload['metrics_valid'], True)
        self.assertEqual(payload['wifi_metrics_available'], True)
        self.assertEqual(payload['wifi_rssi_dbm'], -62.5)
        self.assertEqual(payload['interface_link_rate_mbps'], 72.2)
        self.assertEqual(payload['rx_drop_rate_per_sec'], 1.25)
        self.assertEqual(payload['cpu_utilization_pct'], 35.0)


class SummaryNodePublishBehaviorTest(unittest.TestCase):

    def test_publish_summary_sorts_agents_by_node_id(self):
        agent_1 = LinkHealth()
        agent_1.header.frame_id = 'agent_1'
        agent_2 = LinkHealth()
        agent_2.header.frame_id = 'agent_2'

        station = LinkHealth()
        station.header.frame_id = 'station'

        summary = LinkQualitySummary()
        summary.station_id = 'station'
        summary.agent_count_configured = 2
        summary.agent_count_reporting = 2

        telemetry = AgentTelemetry()
        telemetry.header.frame_id = 'agent_1'
        telemetry.interface_name = 'wlan0'
        telemetry.connection_type = 'wifi'

        node_like = _SummaryNodeLike(
            latest_station=station,
            latest_agent={'agent_2': agent_2, 'agent_1': agent_1},
            latest_telemetry={'agent_1': telemetry},
            latest_summary=summary,
        )

        LinkAssuranceSummaryNode._publish_summary(node_like)

        self.assertEqual(len(node_like._summary_pub.messages), 1)
        parsed = json.loads(node_like._summary_pub.messages[0].data)
        self.assertEqual(parsed['station']['node_id'], 'station')
        self.assertEqual(parsed['agents'][0]['node_id'], 'agent_1')
        self.assertEqual(parsed['agents'][1]['node_id'], 'agent_2')
        self.assertEqual(parsed['agent_telemetry'][0]['node_id'], 'agent_1')
        self.assertEqual(parsed['link_quality_summary']['agent_count_reporting'], 2)


if __name__ == '__main__':
    unittest.main()
