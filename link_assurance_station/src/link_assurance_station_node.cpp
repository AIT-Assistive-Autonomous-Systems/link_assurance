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

#include "link_assurance_station/link_assurance_station_node.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>

#include "link_assurance_core/diagnostics_helpers.hpp"
#include "link_assurance_station/mock_station_service_adapter.hpp"

namespace link_assurance_station
{

LinkAssuranceStationNode::LinkAssuranceStationNode(const rclcpp::NodeOptions & options)
: Node("link_assurance_station", options),
  qos_monitor_([this](const link_assurance_core::QoSEvent & event) {
      if (event.type == link_assurance_core::QoSEventType::LIVELINESS_LOSS) {
        ++liveliness_loss_count_;
      } else if (event.type == link_assurance_core::QoSEventType::DEADLINE_MISS) {
        ++deadline_miss_count_;
      }
    }),
  probe_manager_(std::chrono::milliseconds(declare_parameter<int>("probe_timeout_ms", 500))),
  stats_window_(static_cast<size_t>(declare_parameter<int>("stats_window", 30))),
  outbound_stats_(stats_window_),
  inbound_stats_(stats_window_),
  estimator_(link_assurance_core::EstimatorConfig{}),
  diagnostic_updater_(this)
{
  station_id_ = declare_parameter<std::string>("station_id", "station");
  agent_ids_ = declare_parameter<std::vector<std::string>>(
    "agent_ids", std::vector<std::string>{"agent_1"});

  const bool station_service_enabled = declare_parameter<bool>(
    "mock_station_service_enabled", true);
  station_service_adapter_ = std::make_unique<MockStationServiceAdapter>(station_service_enabled);

  link_assurance_core::EstimatorConfig estimator_config;
  estimator_config.degraded_rtt_ms = declare_parameter<double>("threshold.degraded_rtt_ms", 120.0);
  estimator_config.degraded_jitter_ms = declare_parameter<double>(
    "threshold.degraded_jitter_ms", 40.0);
  estimator_config.degraded_timeout_streak =
    static_cast<uint32_t>(declare_parameter<int>("threshold.degraded_timeout_streak", 2));
  estimator_config.lost_timeout_streak =
    static_cast<uint32_t>(declare_parameter<int>("threshold.lost_timeout_streak", 5));
  estimator_config.lost_liveliness_count =
    static_cast<uint32_t>(declare_parameter<int>("threshold.lost_liveliness_count", 1));
  estimator_config.lost_deadline_count =
    static_cast<uint32_t>(declare_parameter<int>("threshold.lost_deadline_count", 3));
  estimator_.set_config(estimator_config);

  auto sub_options = qos_monitor_.make_subscription_options(station_id_ + "/sub");
  auto pub_options = qos_monitor_.make_publisher_options(station_id_ + "/pub");

  probe_pub_ = create_publisher<link_assurance_msgs::msg::Probe>(
    "/link_assurance/probe", rclcpp::QoS(50), pub_options);
  probe_reply_pub_ = create_publisher<link_assurance_msgs::msg::ProbeReply>(
    "/link_assurance/probe_reply", rclcpp::QoS(50), pub_options);
  station_health_pub_ = create_publisher<link_assurance_msgs::msg::LinkHealth>(
    "/link_assurance/station_health", rclcpp::QoS(20));
  snapshot_pub_ = create_publisher<link_assurance_msgs::msg::HealthSnapshot>(
    "/link_assurance/health_snapshot", rclcpp::QoS(20));
  summary_pub_ = create_publisher<link_assurance_msgs::msg::LinkQualitySummary>(
    "/link_assurance/link_quality_summary", rclcpp::QoS(20));

  probe_sub_ = create_subscription<link_assurance_msgs::msg::Probe>(
    "/link_assurance/probe", rclcpp::QoS(50),
    std::bind(&LinkAssuranceStationNode::on_probe, this, std::placeholders::_1), sub_options);

  probe_reply_sub_ = create_subscription<link_assurance_msgs::msg::ProbeReply>(
    "/link_assurance/probe_reply", rclcpp::QoS(50),
    std::bind(&LinkAssuranceStationNode::on_probe_reply, this, std::placeholders::_1), sub_options);

  for (const auto & agent_id : agent_ids_) {
    const std::string topic = "/link_assurance/agents/" + agent_id + "/health";
    agent_health_subs_.push_back(create_subscription<link_assurance_msgs::msg::LinkHealth>(
      topic, rclcpp::QoS(20),
      std::bind(&LinkAssuranceStationNode::on_agent_health, this, std::placeholders::_1)));
    RCLCPP_INFO(
      get_logger(), "Subscribing to agent health topic: %s", topic.c_str());

    const std::string telemetry_topic = "/link_assurance/agents/" + agent_id + "/telemetry";
    agent_telemetry_subs_.push_back(create_subscription<link_assurance_msgs::msg::AgentTelemetry>(
      telemetry_topic, rclcpp::QoS(10),
      std::bind(&LinkAssuranceStationNode::on_agent_telemetry, this, std::placeholders::_1)));
    RCLCPP_INFO(
      get_logger(), "Subscribing to agent telemetry topic: %s", telemetry_topic.c_str());
  }

  set_station_watchdog_srv_ = create_service<std_srvs::srv::SetBool>(
    "~/set_station_watchdog_healthy",
    std::bind(
      &LinkAssuranceStationNode::set_station_watchdog_healthy, this,
      std::placeholders::_1, std::placeholders::_2));

  set_station_auth_srv_ = create_service<std_srvs::srv::SetBool>(
    "~/set_station_auth_token_present",
    std::bind(
      &LinkAssuranceStationNode::set_station_auth_token_present, this,
      std::placeholders::_1, std::placeholders::_2));

  const auto probe_period_ms = declare_parameter<int>("probe_period_ms", 200);
  const auto health_period_ms = declare_parameter<int>("health_period_ms", 500);
  const auto snapshot_period_ms = declare_parameter<int>("snapshot_period_ms", 500);
  const auto default_agent_health_stale_timeout_ms =
    std::max<int64_t>(1000, static_cast<int64_t>(health_period_ms) * 3);
  const auto default_agent_telemetry_stale_timeout_ms =
    std::max<int64_t>(1500, static_cast<int64_t>(snapshot_period_ms) * 3);

  agent_health_stale_timeout_ms_ = std::chrono::milliseconds(
    std::max<int64_t>(
      100,
      declare_parameter<int64_t>(
        "agent_health_stale_timeout_ms",
        default_agent_health_stale_timeout_ms)));
  agent_telemetry_stale_timeout_ms_ = std::chrono::milliseconds(
    std::max<int64_t>(
      100,
      declare_parameter<int64_t>(
        "agent_telemetry_stale_timeout_ms",
        default_agent_telemetry_stale_timeout_ms)));

  probe_timer_ = create_wall_timer(
    std::chrono::milliseconds(probe_period_ms),
    std::bind(&LinkAssuranceStationNode::send_station_probes, this));

  timeout_timer_ = create_wall_timer(
    std::chrono::milliseconds(100),
    std::bind(&LinkAssuranceStationNode::collect_timeouts, this));

  health_timer_ = create_wall_timer(
    std::chrono::milliseconds(health_period_ms),
    std::bind(&LinkAssuranceStationNode::publish_station_health, this));

  snapshot_timer_ = create_wall_timer(
    std::chrono::milliseconds(snapshot_period_ms),
    std::bind(&LinkAssuranceStationNode::publish_snapshot, this));

  diagnostic_updater_.setHardwareID(station_id_);
  diagnostic_updater_.add(
    "link_assurance_station",
    std::bind(&LinkAssuranceStationNode::update_diagnostics, this, std::placeholders::_1));

  last_external_link_state_ = link_assurance_msgs::msg::LinkHealth::CONNECTED;
}

void LinkAssuranceStationNode::on_probe(const link_assurance_msgs::msg::Probe::SharedPtr msg)
{
  if (msg->responder_id != station_id_ ||
    msg->direction != link_assurance_msgs::msg::Probe::DIRECTION_AGENT_TO_STATION)
  {
    return;
  }

  const auto now = get_clock()->now();
  const auto inbound_ms = static_cast<double>((now - msg->header.stamp).nanoseconds()) / 1e6;
  inbound_stats_.add_rtt_sample(std::max(0.0, inbound_ms));

  const auto reply = probe_manager_.create_reply(*msg, get_clock()->now());
  probe_reply_pub_->publish(reply);
}

void LinkAssuranceStationNode::on_probe_reply(
  const link_assurance_msgs::msg::ProbeReply::SharedPtr msg)
{
  if (msg->initiator_id != station_id_ ||
    msg->direction != link_assurance_msgs::msg::ProbeReply::DIRECTION_STATION_TO_AGENT)
  {
    return;
  }

  auto result = probe_manager_.process_reply(*msg, get_clock()->now());
  if (result.stale) {
    ++stale_reply_count_;
    return;
  }

  if (result.matched) {
    outbound_stats_.add_rtt_sample(result.rtt_ms);
    unanswered_probe_streak_ = 0;
  }

  if (result.timed_out) {
    ++missed_probe_count_;
    ++unanswered_probe_streak_;
    outbound_stats_.record_probe_missed();
  }
}

void LinkAssuranceStationNode::on_agent_health(
  const link_assurance_msgs::msg::LinkHealth::SharedPtr msg)
{
  latest_agent_health_[msg->header.frame_id] = *msg;
  latest_agent_health_timestamp_[msg->header.frame_id] = get_clock()->now();
}

void LinkAssuranceStationNode::on_agent_telemetry(
  const link_assurance_msgs::msg::AgentTelemetry::SharedPtr msg)
{
  latest_agent_telemetry_[msg->header.frame_id] = *msg;
  latest_agent_telemetry_timestamp_[msg->header.frame_id] = get_clock()->now();
}

bool LinkAssuranceStationNode::is_fresh(
  const rclcpp::Time & now,
  const rclcpp::Time & sample_time,
  std::chrono::milliseconds stale_timeout)
{
  return (now - sample_time).nanoseconds() <=
         static_cast<int64_t>(stale_timeout.count()) * 1000000LL;
}

void LinkAssuranceStationNode::prune_stale_agent_cache(const rclcpp::Time & now)
{
  for (auto it = latest_agent_health_timestamp_.begin();
    it != latest_agent_health_timestamp_.end(); )
  {
    if (!is_fresh(now, it->second, agent_health_stale_timeout_ms_)) {
      latest_agent_health_.erase(it->first);
      it = latest_agent_health_timestamp_.erase(it);
      continue;
    }
    ++it;
  }

  for (auto it = latest_agent_telemetry_timestamp_.begin();
    it != latest_agent_telemetry_timestamp_.end(); )
  {
    if (!is_fresh(now, it->second, agent_telemetry_stale_timeout_ms_)) {
      latest_agent_telemetry_.erase(it->first);
      it = latest_agent_telemetry_timestamp_.erase(it);
      continue;
    }
    ++it;
  }
}

void LinkAssuranceStationNode::send_station_probes()
{
  for (const auto & agent_id : agent_ids_) {
    outbound_stats_.record_probe_sent();

    const auto probe = probe_manager_.create_probe(
      station_id_, agent_id,
      link_assurance_msgs::msg::Probe::DIRECTION_STATION_TO_AGENT,
      get_clock()->now());

    probe_pub_->publish(probe);
  }
}

void LinkAssuranceStationNode::collect_timeouts()
{
  for (const auto & timeout : probe_manager_.collect_timeouts(get_clock()->now())) {
    (void)timeout;
    ++missed_probe_count_;
    ++unanswered_probe_streak_;
    outbound_stats_.record_probe_missed();
    qos_monitor_.notify_manual_event(
      link_assurance_core::QoSEventType::DEADLINE_MISS,
      deadline_miss_count_ + 1, station_id_);
  }
}

void LinkAssuranceStationNode::publish_station_health()
{
  const uint32_t interval_stale_reply_count = stale_reply_count_ - prev_stale_reply_count_;
  const uint32_t interval_liveliness_loss_count =
    liveliness_loss_count_ - prev_liveliness_loss_count_;
  const uint32_t interval_deadline_miss_count = deadline_miss_count_ - prev_deadline_miss_count_;

  link_assurance_core::EstimatorInput input;
  input.avg_rtt_ms = outbound_stats_.average_rtt_ms();
  input.jitter_ms = outbound_stats_.jitter_ms();
  input.unanswered_probe_streak = unanswered_probe_streak_;
  input.stale_reply_count = interval_stale_reply_count;
  input.liveliness_loss_count = interval_liveliness_loss_count;
  input.deadline_miss_count = interval_deadline_miss_count;
  input.station_service_state = station_service_adapter_->state();

  const auto output = estimator_.estimate(input);

  link_assurance_msgs::msg::LinkHealth health;
  health.header.stamp = get_clock()->now();
  health.header.frame_id = station_id_;
  health.external_link_state = output.external_link_state;
  health.station_service_state = input.station_service_state;
  health.rtt_ms_outbound = outbound_stats_.average_rtt_ms();
  health.rtt_ms_inbound = inbound_stats_.average_rtt_ms();
  health.jitter_ms_outbound = outbound_stats_.jitter_ms();
  health.jitter_ms_inbound = inbound_stats_.jitter_ms();
  health.missed_probe_count = missed_probe_count_;
  health.stale_reply_count = stale_reply_count_;
  health.liveliness_loss_count = liveliness_loss_count_;
  health.deadline_miss_count = deadline_miss_count_;

  prev_stale_reply_count_ = stale_reply_count_;
  prev_liveliness_loss_count_ = liveliness_loss_count_;
  prev_deadline_miss_count_ = deadline_miss_count_;

  last_external_link_state_ = health.external_link_state;

  station_health_pub_->publish(health);
  diagnostic_updater_.force_update();
}

void LinkAssuranceStationNode::publish_snapshot()
{
  prune_stale_agent_cache(get_clock()->now());

  link_assurance_msgs::msg::HealthSnapshot snapshot;
  snapshot.header.stamp = get_clock()->now();
  snapshot.header.frame_id = station_id_;

  for (const auto & agent_id : agent_ids_) {
    auto it = latest_agent_health_.find(agent_id);
    if (it != latest_agent_health_.end()) {
      snapshot.health.push_back(it->second);
    }
  }

  snapshot_pub_->publish(snapshot);
  publish_link_quality_summary();
}

void LinkAssuranceStationNode::publish_link_quality_summary()
{
  link_assurance_msgs::msg::LinkQualitySummary summary;
  summary.header.stamp = get_clock()->now();
  summary.header.frame_id = station_id_;
  summary.station_id = station_id_;
  summary.agent_count_configured = static_cast<uint32_t>(agent_ids_.size());

  double rtt_sum = 0.0;
  double jitter_sum = 0.0;
  double cpu_sum = 0.0;
  uint32_t cpu_count = 0;
  double worst_rtt = std::numeric_limits<double>::lowest();
  double worst_jitter = std::numeric_limits<double>::lowest();
  double highest_drop_rate = std::numeric_limits<double>::lowest();
  double weakest_rssi = std::numeric_limits<double>::max();
  bool has_drop_rate = false;
  bool has_rssi = false;

  for (const auto & agent_id : agent_ids_) {
    const auto it = latest_agent_health_.find(agent_id);
    if (it == latest_agent_health_.end()) {
      continue;
    }

    const auto & health = it->second;
    ++summary.agent_count_reporting;

    if (health.external_link_state == link_assurance_msgs::msg::LinkHealth::CONNECTED) {
      ++summary.connected_count;
    } else if (health.external_link_state == link_assurance_msgs::msg::LinkHealth::DEGRADED) {
      ++summary.degraded_count;
    } else if (health.external_link_state == link_assurance_msgs::msg::LinkHealth::LOST) {
      ++summary.lost_count;
    }


    rtt_sum += health.rtt_ms_outbound;
    jitter_sum += health.jitter_ms_outbound;
    summary.total_missed_probe_count += health.missed_probe_count;
    summary.total_stale_reply_count += health.stale_reply_count;

    if (health.rtt_ms_outbound > worst_rtt) {
      worst_rtt = health.rtt_ms_outbound;
      summary.worst_agent_rtt_ms_outbound = health.rtt_ms_outbound;
      summary.worst_agent_rtt_node_id = health.header.frame_id;
    }

    if (health.jitter_ms_outbound > worst_jitter) {
      worst_jitter = health.jitter_ms_outbound;
      summary.worst_agent_jitter_ms_outbound = health.jitter_ms_outbound;
      summary.worst_agent_jitter_node_id = health.header.frame_id;
    }

    auto telemetry_it = latest_agent_telemetry_.find(agent_id);
    if (telemetry_it != latest_agent_telemetry_.end()) {
      const auto & telemetry = telemetry_it->second;
      ++summary.telemetry_reporting_count;

      if (!telemetry.metrics_valid) {
        ++summary.telemetry_stale_count;
      }

      if (!std::isnan(telemetry.cpu_utilization_pct)) {
        cpu_sum += telemetry.cpu_utilization_pct;
        ++cpu_count;
      }

      if (!std::isnan(telemetry.rx_drop_rate_per_sec)) {
        const double drop_rate = static_cast<double>(telemetry.rx_drop_rate_per_sec);
        if (!has_drop_rate || drop_rate > highest_drop_rate) {
          has_drop_rate = true;
          highest_drop_rate = drop_rate;
          summary.highest_agent_rx_drop_rate_per_sec = drop_rate;
          summary.highest_agent_rx_drop_node_id = telemetry.header.frame_id;
        }
      }

      if (!std::isnan(telemetry.wifi_rssi_dbm)) {
        const double rssi = static_cast<double>(telemetry.wifi_rssi_dbm);
        if (!has_rssi || rssi < weakest_rssi) {
          has_rssi = true;
          weakest_rssi = rssi;
          summary.weakest_agent_rssi_dbm = rssi;
          summary.weakest_agent_rssi_node_id = telemetry.header.frame_id;
        }
      }
    }
  }

  if (summary.agent_count_reporting > 0) {
    const auto reporting = static_cast<double>(summary.agent_count_reporting);
    summary.average_agent_rtt_ms_outbound = rtt_sum / reporting;
    summary.average_agent_jitter_ms_outbound = jitter_sum / reporting;
  }
  if (cpu_count > 0U) {
    summary.average_agent_cpu_utilization_pct = cpu_sum / static_cast<double>(cpu_count);
  }
  if (!has_drop_rate) {
    summary.highest_agent_rx_drop_rate_per_sec = std::numeric_limits<double>::quiet_NaN();
    summary.highest_agent_rx_drop_node_id = "";
  }
  if (!has_rssi) {
    summary.weakest_agent_rssi_dbm = std::numeric_limits<double>::quiet_NaN();
    summary.weakest_agent_rssi_node_id = "";
  }

  summary_pub_->publish(summary);
}

void LinkAssuranceStationNode::update_diagnostics(
  diagnostic_updater::DiagnosticStatusWrapper & stat)
{
  link_assurance_msgs::msg::LinkHealth health;
  health.header.stamp = get_clock()->now();
  health.header.frame_id = station_id_;
  health.external_link_state = last_external_link_state_;
  health.station_service_state = station_service_adapter_->state();
  health.rtt_ms_outbound = outbound_stats_.average_rtt_ms();
  health.rtt_ms_inbound = inbound_stats_.average_rtt_ms();
  health.jitter_ms_outbound = outbound_stats_.jitter_ms();
  health.jitter_ms_inbound = inbound_stats_.jitter_ms();
  health.missed_probe_count = missed_probe_count_;
  health.stale_reply_count = stale_reply_count_;
  health.liveliness_loss_count = liveliness_loss_count_;
  health.deadline_miss_count = deadline_miss_count_;

  link_assurance_core::fill_diagnostic_status(health, stat);
  stat.add("tracked_agents", static_cast<int>(latest_agent_health_.size()));
  stat.add("tracked_agent_telemetry", static_cast<int>(latest_agent_telemetry_.size()));
}

void LinkAssuranceStationNode::set_station_watchdog_healthy(
  const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
  std::shared_ptr<std_srvs::srv::SetBool::Response> response)
{
  station_service_adapter_->set_station_watchdog_healthy(request->data);
  response->success = true;
  response->message = request->data ? "watchdog healthy" : "watchdog failure";
}

void LinkAssuranceStationNode::set_station_auth_token_present(
  const std::shared_ptr<std_srvs::srv::SetBool::Request> request,
  std::shared_ptr<std_srvs::srv::SetBool::Response> response)
{
  station_service_adapter_->set_station_auth_token_present(request->data);
  response->success = true;
  response->message = request->data ? "auth token present" : "auth token absent";
}

}  // namespace link_assurance_station
