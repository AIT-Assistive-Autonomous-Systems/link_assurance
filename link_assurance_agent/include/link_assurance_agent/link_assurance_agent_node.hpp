// Copyright 2026 Marco Wallner
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#ifndef LINK_ASSURANCE_AGENT__LINK_ASSURANCE_AGENT_NODE_HPP_
#define LINK_ASSURANCE_AGENT__LINK_ASSURANCE_AGENT_NODE_HPP_

#include <memory>
#include <string>

#include "diagnostic_updater/diagnostic_updater.hpp"
#include "link_assurance_agent/os_telemetry_collector.hpp"
#include "link_assurance_msgs/msg/agent_telemetry.hpp"
#include "link_assurance_core/link_state_estimator.hpp"
#include "link_assurance_core/qos_event_monitor.hpp"
#include "link_assurance_core/rolling_statistics.hpp"
#include "link_assurance_core/rtt_probe_manager.hpp"
#include "link_assurance_msgs/msg/link_health.hpp"
#include "link_assurance_msgs/msg/probe.hpp"
#include "link_assurance_msgs/msg/probe_reply.hpp"
#include "rclcpp/rclcpp.hpp"

namespace link_assurance_agent
{

class LinkAssuranceAgentNode : public rclcpp::Node
{
public:
  explicit LinkAssuranceAgentNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void on_probe(const link_assurance_msgs::msg::Probe::SharedPtr msg);
  void on_probe_reply(const link_assurance_msgs::msg::ProbeReply::SharedPtr msg);

  void send_probe();
  void collect_timeouts();
  void publish_health();
  void publish_telemetry();
  void update_diagnostics(diagnostic_updater::DiagnosticStatusWrapper & stat);

  std::string node_id_;
  std::string station_id_;

  rclcpp::Publisher<link_assurance_msgs::msg::Probe>::SharedPtr probe_pub_;
  rclcpp::Publisher<link_assurance_msgs::msg::ProbeReply>::SharedPtr probe_reply_pub_;
  rclcpp::Publisher<link_assurance_msgs::msg::LinkHealth>::SharedPtr health_pub_;
  rclcpp::Publisher<link_assurance_msgs::msg::AgentTelemetry>::SharedPtr telemetry_pub_;

  rclcpp::Subscription<link_assurance_msgs::msg::Probe>::SharedPtr probe_sub_;
  rclcpp::Subscription<link_assurance_msgs::msg::ProbeReply>::SharedPtr probe_reply_sub_;

  rclcpp::TimerBase::SharedPtr probe_timer_;
  rclcpp::TimerBase::SharedPtr timeout_timer_;
  rclcpp::TimerBase::SharedPtr publish_timer_;
  rclcpp::TimerBase::SharedPtr telemetry_timer_;
  std::unique_ptr<OSTelemetryCollector> telemetry_collector_;

  link_assurance_core::QoSEventMonitor qos_monitor_;
  link_assurance_core::RTTProbeManager probe_manager_;
  size_t stats_window_{30};
  link_assurance_core::RollingStatistics outbound_stats_;
  link_assurance_core::RollingStatistics inbound_stats_;
  link_assurance_core::LinkStateEstimator estimator_;

  diagnostic_updater::Updater diagnostic_updater_;

  uint32_t missed_probe_count_{0};
  uint32_t stale_reply_count_{0};
  uint32_t liveliness_loss_count_{0};
  uint32_t deadline_miss_count_{0};
  uint32_t unanswered_probe_streak_{0};
  uint32_t prev_stale_reply_count_{0};
  uint32_t prev_liveliness_loss_count_{0};
  uint32_t prev_deadline_miss_count_{0};
  uint8_t last_external_link_state_{0};

  bool telemetry_enabled_{true};
  bool has_last_telemetry_{false};
  link_assurance_msgs::msg::AgentTelemetry last_telemetry_{};
};

}  // namespace link_assurance_agent

#endif  // LINK_ASSURANCE_AGENT__LINK_ASSURANCE_AGENT_NODE_HPP_
