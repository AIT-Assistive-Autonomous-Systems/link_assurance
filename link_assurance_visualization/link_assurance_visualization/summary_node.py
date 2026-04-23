#!/usr/bin/env python3

import json
import math
from typing import Any, Dict

import rclpy
from rclpy.executors import ExternalShutdownException
from rclpy.node import Node

from link_assurance_msgs.msg import AgentTelemetry, HealthSnapshot, LinkHealth, LinkQualitySummary
from std_msgs.msg import String


class LinkAssuranceSummaryNode(Node):
    def __init__(self) -> None:
        super().__init__("link_assurance_summary")

        self._latest_agent: Dict[str, LinkHealth] = {}
        self._latest_agent_telemetry: Dict[str, AgentTelemetry] = {}
        self._latest_station: LinkHealth | None = None
        self._latest_link_quality_summary: LinkQualitySummary | None = None
        self._agent_health_subscriptions: Dict[str, Any] = {}
        self._agent_telemetry_subscriptions: Dict[str, Any] = {}

        self._summary_pub = self.create_publisher(String, "/link_assurance/visualization/summary", 20)

        self.create_subscription(LinkHealth, "/link_assurance/station_health", self._on_station_health, 20)
        self.create_subscription(HealthSnapshot, "/link_assurance/health_snapshot", self._on_snapshot, 20)
        self.create_subscription(
            LinkQualitySummary,
            "/link_assurance/link_quality_summary",
            self._on_link_quality_summary,
            20,
        )

        period_ms = int(self.declare_parameter("publish_period_ms", 500).value)
        self._timer = self.create_timer(period_ms / 1000.0, self._publish_summary)
        self._discovery_timer = self.create_timer(1.0, self._refresh_agent_health_subscriptions)
        self._telemetry_discovery_timer = self.create_timer(
            1.0, self._refresh_agent_telemetry_subscriptions
        )
        self._refresh_agent_health_subscriptions()
        self._refresh_agent_telemetry_subscriptions()

    def _on_agent_health(self, msg: LinkHealth) -> None:
        self._latest_agent[msg.header.frame_id] = msg

    def _on_station_health(self, msg: LinkHealth) -> None:
        self._latest_station = msg

    def _on_agent_telemetry(self, msg: AgentTelemetry) -> None:
        self._latest_agent_telemetry[msg.header.frame_id] = msg

    def _on_link_quality_summary(self, msg: LinkQualitySummary) -> None:
        self._latest_link_quality_summary = msg

    def _on_snapshot(self, msg: HealthSnapshot) -> None:
        for health in msg.health:
            self._latest_agent[health.header.frame_id] = health

    def _refresh_agent_health_subscriptions(self) -> None:
        for topic, topic_types in self.get_topic_names_and_types():
            if not topic.startswith("/link_assurance/agents/") or not topic.endswith("/health"):
                continue
            if "link_assurance_msgs/msg/LinkHealth" not in topic_types:
                continue
            if topic in self._agent_health_subscriptions:
                continue

            self._agent_health_subscriptions[topic] = self.create_subscription(
                LinkHealth, topic, self._on_agent_health, 20
            )
            self.get_logger().info(f"Subscribed to per-agent health topic: {topic}")

    def _refresh_agent_telemetry_subscriptions(self) -> None:
        for topic, topic_types in self.get_topic_names_and_types():
            if not topic.startswith("/link_assurance/agents/") or not topic.endswith("/telemetry"):
                continue
            if "link_assurance_msgs/msg/AgentTelemetry" not in topic_types:
                continue
            if topic in self._agent_telemetry_subscriptions:
                continue

            self._agent_telemetry_subscriptions[topic] = self.create_subscription(
                AgentTelemetry, topic, self._on_agent_telemetry, 20
            )
            self.get_logger().info(f"Subscribed to per-agent telemetry topic: {topic}")

    def _publish_summary(self) -> None:
        payload = {
            "station": self._serialize_health(self._latest_station),
            "agents": [
                self._serialize_health(self._latest_agent[node_id])
                for node_id in sorted(self._latest_agent.keys())
            ],
            "agent_telemetry": [
                self._serialize_agent_telemetry(self._latest_agent_telemetry[node_id])
                for node_id in sorted(self._latest_agent_telemetry.keys())
            ],
            "link_quality_summary": self._serialize_link_quality_summary(
                self._latest_link_quality_summary
            ),
        }
        out = String()
        out.data = json.dumps(payload)
        self._summary_pub.publish(out)

    @staticmethod
    def _serialize_health(msg: LinkHealth | None) -> dict:
        if msg is None:
            return {
                "node_id": "",
                "external_link_state": None,
            }

        return {
            "node_id": msg.header.frame_id,
            "external_link_state": int(msg.external_link_state),
            "station_service_state": int(msg.station_service_state),
            "rtt_ms_outbound": msg.rtt_ms_outbound,
            "rtt_ms_inbound": msg.rtt_ms_inbound,
            "jitter_ms_outbound": msg.jitter_ms_outbound,
            "jitter_ms_inbound": msg.jitter_ms_inbound,
            "missed_probe_count": int(msg.missed_probe_count),
            "stale_reply_count": int(msg.stale_reply_count),
            "liveliness_loss_count": int(msg.liveliness_loss_count),
            "deadline_miss_count": int(msg.deadline_miss_count),
        }

    @staticmethod
    def _serialize_agent_telemetry(msg: AgentTelemetry | None) -> dict:
        if msg is None:
            return {
                "node_id": "",
                "interface_name": "",
                "metrics_valid": False,
            }

        return {
            "node_id": msg.header.frame_id,
            "interface_name": msg.interface_name,
            "connection_type": msg.connection_type,
            "interface_up": bool(msg.interface_up),
            "metrics_valid": bool(msg.metrics_valid),
            "wifi_metrics_available": bool(msg.wifi_metrics_available),
            "wifi_rssi_dbm": LinkAssuranceSummaryNode._float_or_none(msg.wifi_rssi_dbm),
            "interface_link_rate_mbps": LinkAssuranceSummaryNode._float_or_none(
                msg.interface_link_rate_mbps
            ),
            "rx_drop_rate_per_sec": LinkAssuranceSummaryNode._float_or_none(
                msg.rx_drop_rate_per_sec
            ),
            "rx_error_rate_per_sec": LinkAssuranceSummaryNode._float_or_none(
                msg.rx_error_rate_per_sec
            ),
            "cpu_utilization_pct": LinkAssuranceSummaryNode._float_or_none(
                msg.cpu_utilization_pct
            ),
            "memory_available_bytes": int(msg.memory_available_bytes),
            "sample_age_ms": int(msg.sample_age_ms),
        }

    @staticmethod
    def _float_or_none(value: float) -> float | None:
        return None if math.isnan(value) else value

    @staticmethod
    def _serialize_link_quality_summary(msg: LinkQualitySummary | None) -> dict:
        if msg is None:
            return {
                "station_id": "",
                "agent_count_configured": 0,
                "agent_count_reporting": 0,
            }

        return {
            "station_id": msg.station_id,
            "agent_count_configured": int(msg.agent_count_configured),
            "agent_count_reporting": int(msg.agent_count_reporting),
            "connected_count": int(msg.connected_count),
            "degraded_count": int(msg.degraded_count),
            "lost_count": int(msg.lost_count),
            "normal_count": int(msg.normal_count),
            "fallback_active_count": int(msg.fallback_active_count),
            "recovering_count": int(msg.recovering_count),
            "average_agent_rtt_ms_outbound": msg.average_agent_rtt_ms_outbound,
            "average_agent_jitter_ms_outbound": msg.average_agent_jitter_ms_outbound,
            "worst_agent_rtt_ms_outbound": msg.worst_agent_rtt_ms_outbound,
            "worst_agent_rtt_node_id": msg.worst_agent_rtt_node_id,
            "worst_agent_jitter_ms_outbound": msg.worst_agent_jitter_ms_outbound,
            "worst_agent_jitter_node_id": msg.worst_agent_jitter_node_id,
            "total_missed_probe_count": int(msg.total_missed_probe_count),
            "total_stale_reply_count": int(msg.total_stale_reply_count),
            "telemetry_reporting_count": int(msg.telemetry_reporting_count),
            "telemetry_stale_count": int(msg.telemetry_stale_count),
            "average_agent_cpu_utilization_pct": LinkAssuranceSummaryNode._float_or_none(
                msg.average_agent_cpu_utilization_pct
            ),
            "highest_agent_rx_drop_rate_per_sec": LinkAssuranceSummaryNode._float_or_none(
                msg.highest_agent_rx_drop_rate_per_sec
            ),
            "highest_agent_rx_drop_node_id": msg.highest_agent_rx_drop_node_id,
            "weakest_agent_rssi_dbm": LinkAssuranceSummaryNode._float_or_none(
                msg.weakest_agent_rssi_dbm
            ),
            "weakest_agent_rssi_node_id": msg.weakest_agent_rssi_node_id,
        }


def main() -> None:
    rclpy.init()
    node = LinkAssuranceSummaryNode()
    try:
        rclpy.spin(node)
    except (KeyboardInterrupt, ExternalShutdownException):
        pass
    except Exception:
        # During signal-driven shutdown, executor internals can raise once the
        # context is no longer valid. Suppress only if shutdown is already in progress.
        if rclpy.ok():
            raise
    finally:
        node.destroy_node()
        if rclpy.ok():
            rclpy.shutdown()


if __name__ == "__main__":
    main()
