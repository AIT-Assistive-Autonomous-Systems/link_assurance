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

#ifndef LINK_ASSURANCE_STATION__LINK_ASSURANCE_STATION_NODE_HPP_
#define LINK_ASSURANCE_STATION__LINK_ASSURANCE_STATION_NODE_HPP_

#include <chrono>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include "diagnostic_updater/diagnostic_updater.hpp"
#include "link_assurance_core/link_state_estimator.hpp"
#include "link_assurance_core/qos_event_monitor.hpp"
#include "link_assurance_core/rolling_statistics.hpp"
#include "link_assurance_core/rtt_probe_manager.hpp"
#include "link_assurance_msgs/msg/agent_telemetry.hpp"
#include "link_assurance_msgs/msg/health_snapshot.hpp"
#include "link_assurance_msgs/msg/link_health.hpp"
#include "link_assurance_msgs/msg/link_quality_summary.hpp"
#include "link_assurance_msgs/msg/probe.hpp"
#include "link_assurance_msgs/msg/probe_reply.hpp"
#include "link_assurance_station/station_service_adapter.hpp"
#include "rclcpp/rclcpp.hpp"
#include "std_srvs/srv/set_bool.hpp"

namespace link_assurance_station
{

class LinkAssuranceStationNode : public rclcpp::Node
{
public:
  explicit LinkAssuranceStationNode(const rclcpp::NodeOptions & options = rclcpp::NodeOptions());

private:
  void on_probe(const link_assurance_msgs::msg::Probe::SharedPtr msg);
  void on_probe_reply(const link_assurance_msgs::msg::ProbeReply::SharedPtr msg);
  void on_agent_health(const link_assurance_msgs::msg::LinkHealth::SharedPtr msg);
  void on_agent_telemetry(const link_assurance_msgs::msg::AgentTelemetry::SharedPtr msg);

  void send_station_probes();
  void collect_timeouts();
  void publish_station_health();
  void publish_snapshot();
  void publish_link_quality_summary();
  void prune_stale_agent_cache(const rclcpp::Time & now);
  static bool is_fresh(
    const rclcpp::Time & now,
    const rclcpp::Time & sample_time,
    std::chrono::milliseconds stale_timeout);
  void update_diagnostics(diagnostic_updater::DiagnosticStatusWrapper & stat);

  void set_station_watchdog_healthy(
    const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
    std::shared_ptr<std_srvs::srv::SetBool::Response> response);
  void set_station_auth_token_present(
    const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
    std::shared_ptr<std_srvs::srv::SetBool::Response> response);

  std::string station_id_;
  std::vector<std::string> agent_ids_;

  rclcpp::Publisher<link_assurance_msgs::msg::Probe>::SharedPtr probe_pub_;
  rclcpp::Publisher<link_assurance_msgs::msg::ProbeReply>::SharedPtr probe_reply_pub_;
  rclcpp::Publisher<link_assurance_msgs::msg::LinkHealth>::SharedPtr station_health_pub_;
  rclcpp::Publisher<link_assurance_msgs::msg::HealthSnapshot>::SharedPtr snapshot_pub_;
  rclcpp::Publisher<link_assurance_msgs::msg::LinkQualitySummary>::SharedPtr summary_pub_;

  rclcpp::Subscription<link_assurance_msgs::msg::Probe>::SharedPtr probe_sub_;
  rclcpp::Subscription<link_assurance_msgs::msg::ProbeReply>::SharedPtr probe_reply_sub_;
  std::vector<rclcpp::Subscription<link_assurance_msgs::msg::LinkHealth>::SharedPtr>
  agent_health_subs_;
  std::vector<rclcpp::Subscription<link_assurance_msgs::msg::AgentTelemetry>::SharedPtr>
  agent_telemetry_subs_;

  rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr set_station_watchdog_srv_;
  rclcpp::Service<std_srvs::srv::SetBool>::SharedPtr set_station_auth_srv_;

  rclcpp::TimerBase::SharedPtr probe_timer_;
  rclcpp::TimerBase::SharedPtr timeout_timer_;
  rclcpp::TimerBase::SharedPtr health_timer_;
  rclcpp::TimerBase::SharedPtr snapshot_timer_;

  std::unique_ptr<StationServiceAdapter> station_service_adapter_;

  link_assurance_core::QoSEventMonitor qos_monitor_;
  link_assurance_core::RTTProbeManager probe_manager_;
  size_t stats_window_{30};
  link_assurance_core::RollingStatistics outbound_stats_;
  link_assurance_core::RollingStatistics inbound_stats_;
  link_assurance_core::LinkStateEstimator estimator_;

  diagnostic_updater::Updater diagnostic_updater_;

  std::unordered_map<std::string, link_assurance_msgs::msg::LinkHealth> latest_agent_health_;
  std::unordered_map<std::string, rclcpp::Time> latest_agent_health_timestamp_;
  std::unordered_map<std::string, link_assurance_msgs::msg::AgentTelemetry> latest_agent_telemetry_;
  std::unordered_map<std::string, rclcpp::Time> latest_agent_telemetry_timestamp_;
  std::chrono::milliseconds agent_health_stale_timeout_ms_{2000};
  std::chrono::milliseconds agent_telemetry_stale_timeout_ms_{3000};

  uint32_t missed_probe_count_{0};
  uint32_t stale_reply_count_{0};
  uint32_t liveliness_loss_count_{0};
  uint32_t deadline_miss_count_{0};
  uint32_t unanswered_probe_streak_{0};
  uint32_t prev_stale_reply_count_{0};
  uint32_t prev_liveliness_loss_count_{0};
  uint32_t prev_deadline_miss_count_{0};
  uint8_t last_external_link_state_{0};
};

}  // namespace link_assurance_station

#endif  // LINK_ASSURANCE_STATION__LINK_ASSURANCE_STATION_NODE_HPP_
