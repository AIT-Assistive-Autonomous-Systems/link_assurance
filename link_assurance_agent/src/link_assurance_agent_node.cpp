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

#include "link_assurance_agent/link_assurance_agent_node.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>

#include "link_assurance_core/diagnostics_helpers.hpp"

namespace link_assurance_agent
{

LinkAssuranceAgentNode::LinkAssuranceAgentNode(const rclcpp::NodeOptions & options)
: Node("link_assurance_agent", options),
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
  node_id_ = declare_parameter<std::string>("node_id", std::string(get_name()));
  station_id_ = declare_parameter<std::string>("station_id", "station");

  telemetry_enabled_ = declare_parameter<bool>("telemetry_enabled", true);
  const auto telemetry_interface = declare_parameter<std::string>("telemetry_interface", "auto");
  const auto telemetry_period_ms = std::max<int64_t>(
    100,
    declare_parameter<int64_t>("telemetry_period_ms", 1000));
  const auto telemetry_ewma_alpha = declare_parameter<double>("telemetry_ewma_alpha", 0.2);
  const auto telemetry_stale_timeout_ms = std::max<int64_t>(
    1000,
    declare_parameter<int64_t>("telemetry_stale_timeout_ms", 5000));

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

  auto sub_options = qos_monitor_.make_subscription_options(node_id_ + "/sub");
  auto pub_options = qos_monitor_.make_publisher_options(node_id_ + "/pub");

  probe_pub_ = create_publisher<link_assurance_msgs::msg::Probe>(
    "/link_assurance/probe", rclcpp::QoS(20), pub_options);
  probe_reply_pub_ = create_publisher<link_assurance_msgs::msg::ProbeReply>(
    "/link_assurance/probe_reply", rclcpp::QoS(20), pub_options);
  health_pub_ = create_publisher<link_assurance_msgs::msg::LinkHealth>(
    "health", rclcpp::QoS(20));
  if (telemetry_enabled_) {
    telemetry_pub_ = create_publisher<link_assurance_msgs::msg::AgentTelemetry>(
      "telemetry", rclcpp::QoS(10));
    telemetry_collector_ = std::make_unique<OSTelemetryCollector>(
      telemetry_interface,
      telemetry_ewma_alpha,
      std::chrono::milliseconds(telemetry_stale_timeout_ms));
  }

  probe_sub_ = create_subscription<link_assurance_msgs::msg::Probe>(
    "/link_assurance/probe", rclcpp::QoS(20),
    std::bind(&LinkAssuranceAgentNode::on_probe, this, std::placeholders::_1), sub_options);

  probe_reply_sub_ = create_subscription<link_assurance_msgs::msg::ProbeReply>(
    "/link_assurance/probe_reply", rclcpp::QoS(20),
    std::bind(&LinkAssuranceAgentNode::on_probe_reply, this, std::placeholders::_1), sub_options);

  const auto probe_period_ms = declare_parameter<int>("probe_period_ms", 200);
  const auto health_period_ms = declare_parameter<int>("health_period_ms", 500);

  probe_timer_ = create_wall_timer(
    std::chrono::milliseconds(probe_period_ms),
    std::bind(&LinkAssuranceAgentNode::send_probe, this));

  timeout_timer_ = create_wall_timer(
    std::chrono::milliseconds(100),
    std::bind(&LinkAssuranceAgentNode::collect_timeouts, this));

  publish_timer_ = create_wall_timer(
    std::chrono::milliseconds(health_period_ms),
    std::bind(&LinkAssuranceAgentNode::publish_health, this));
  if (telemetry_enabled_) {
    telemetry_timer_ = create_wall_timer(
      std::chrono::milliseconds(telemetry_period_ms),
      std::bind(&LinkAssuranceAgentNode::publish_telemetry, this));
  }

  diagnostic_updater_.setHardwareID(node_id_);
  diagnostic_updater_.add(
    "link_assurance_agent",
    std::bind(&LinkAssuranceAgentNode::update_diagnostics, this, std::placeholders::_1));

  RCLCPP_INFO(
    get_logger(),
    "Agent '%s' started (namespace: %s)",
    node_id_.c_str(), get_namespace());
  if (telemetry_enabled_) {
    RCLCPP_INFO(
      get_logger(),
      "Agent '%s' publishing telemetry",
      node_id_.c_str());
  }

  last_external_link_state_ = link_assurance_msgs::msg::LinkHealth::CONNECTED;
}

void LinkAssuranceAgentNode::on_probe(const link_assurance_msgs::msg::Probe::SharedPtr msg)
{
  if (msg->responder_id != node_id_ ||
    msg->direction != link_assurance_msgs::msg::Probe::DIRECTION_STATION_TO_AGENT)
  {
    return;
  }

  const auto now = get_clock()->now();
  const auto inbound_ms = static_cast<double>((now - msg->header.stamp).nanoseconds()) / 1e6;
  inbound_stats_.add_rtt_sample(std::max(0.0, inbound_ms));

  const auto reply = probe_manager_.create_reply(*msg, get_clock()->now());
  probe_reply_pub_->publish(reply);
}

void LinkAssuranceAgentNode::on_probe_reply(
  const link_assurance_msgs::msg::ProbeReply::SharedPtr msg)
{
  if (msg->initiator_id != node_id_ ||
    msg->direction != link_assurance_msgs::msg::ProbeReply::DIRECTION_AGENT_TO_STATION)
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

void LinkAssuranceAgentNode::send_probe()
{
  outbound_stats_.record_probe_sent();

  const auto probe = probe_manager_.create_probe(
    node_id_, station_id_,
    link_assurance_msgs::msg::Probe::DIRECTION_AGENT_TO_STATION,
    get_clock()->now());

  probe_pub_->publish(probe);
}

void LinkAssuranceAgentNode::collect_timeouts()
{
  for (const auto & timeout : probe_manager_.collect_timeouts(get_clock()->now())) {
    (void)timeout;
    ++missed_probe_count_;
    ++unanswered_probe_streak_;
    outbound_stats_.record_probe_missed();
    qos_monitor_.notify_manual_event(
      link_assurance_core::QoSEventType::DEADLINE_MISS,
      deadline_miss_count_ + 1, node_id_);
  }
}

void LinkAssuranceAgentNode::publish_health()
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
  input.station_service_state = link_assurance_msgs::msg::LinkHealth::NOT_CONFIGURED;

  const auto output = estimator_.estimate(input);

  link_assurance_msgs::msg::LinkHealth health;
  health.header.stamp = get_clock()->now();
  health.header.frame_id = node_id_;
  health.external_link_state = output.external_link_state;
  health.station_service_state = link_assurance_msgs::msg::LinkHealth::NOT_CONFIGURED;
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

  health_pub_->publish(health);
  diagnostic_updater_.force_update();
}

void LinkAssuranceAgentNode::publish_telemetry()
{
  if (!telemetry_enabled_ || !telemetry_collector_ || !telemetry_pub_) {
    return;
  }

  auto telemetry = telemetry_collector_->collect(get_clock()->now(), node_id_);
  last_telemetry_ = telemetry;
  has_last_telemetry_ = true;
  telemetry_pub_->publish(telemetry);
}

void LinkAssuranceAgentNode::update_diagnostics(diagnostic_updater::DiagnosticStatusWrapper & stat)
{
  link_assurance_msgs::msg::LinkHealth health;
  health.header.stamp = get_clock()->now();
  health.header.frame_id = node_id_;
  health.external_link_state = last_external_link_state_;
  health.station_service_state = link_assurance_msgs::msg::LinkHealth::NOT_CONFIGURED;
  health.rtt_ms_outbound = outbound_stats_.average_rtt_ms();
  health.rtt_ms_inbound = inbound_stats_.average_rtt_ms();
  health.jitter_ms_outbound = outbound_stats_.jitter_ms();
  health.jitter_ms_inbound = inbound_stats_.jitter_ms();
  health.missed_probe_count = missed_probe_count_;
  health.stale_reply_count = stale_reply_count_;
  health.liveliness_loss_count = liveliness_loss_count_;
  health.deadline_miss_count = deadline_miss_count_;

  link_assurance_core::fill_diagnostic_status(health, stat);

  if (has_last_telemetry_) {
    stat.add("telemetry_interface", last_telemetry_.interface_name);
    stat.add("telemetry_metrics_valid", last_telemetry_.metrics_valid ? 1 : 0);
    stat.add("telemetry_interface_up", last_telemetry_.interface_up ? 1 : 0);
    stat.add("telemetry_sample_age_ms", static_cast<int>(last_telemetry_.sample_age_ms));

    stat.add("telemetry_connection_type", last_telemetry_.connection_type);
    stat.add(
      "telemetry_wifi_metrics_available",
      last_telemetry_.wifi_metrics_available ? 1 : 0);

    if (!std::isnan(last_telemetry_.wifi_rssi_dbm)) {
      stat.add("telemetry_wifi_rssi_dbm", last_telemetry_.wifi_rssi_dbm);
    }
    if (!std::isnan(last_telemetry_.interface_link_rate_mbps)) {
      stat.add("telemetry_interface_link_rate_mbps", last_telemetry_.interface_link_rate_mbps);
    }
    if (!std::isnan(last_telemetry_.rx_drop_rate_per_sec)) {
      stat.add("telemetry_rx_drop_rate_per_sec", last_telemetry_.rx_drop_rate_per_sec);
    }
    if (!std::isnan(last_telemetry_.rx_error_rate_per_sec)) {
      stat.add("telemetry_rx_error_rate_per_sec", last_telemetry_.rx_error_rate_per_sec);
    }
    if (!std::isnan(last_telemetry_.cpu_utilization_pct)) {
      stat.add("telemetry_cpu_utilization_pct", last_telemetry_.cpu_utilization_pct);
    }

    stat.add(
      "telemetry_memory_available_bytes",
      static_cast<double>(last_telemetry_.memory_available_bytes));
  }
}

}  // namespace link_assurance_agent
