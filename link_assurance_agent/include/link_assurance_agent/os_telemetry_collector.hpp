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

#ifndef LINK_ASSURANCE_AGENT__OS_TELEMETRY_COLLECTOR_HPP_
#define LINK_ASSURANCE_AGENT__OS_TELEMETRY_COLLECTOR_HPP_

#include <chrono>
#include <string>

#include "link_assurance_msgs/msg/agent_telemetry.hpp"
#include "rclcpp/time.hpp"

namespace link_assurance_agent
{

class OSTelemetryCollector
{
public:
  OSTelemetryCollector(
    std::string interface_name,
    double ewma_alpha,
    std::chrono::milliseconds stale_timeout);

  link_assurance_msgs::msg::AgentTelemetry collect(
    const rclcpp::Time & now,
    const std::string & node_id);

private:
  static std::string resolve_interface_name(const std::string & requested_interface);
  static std::string detect_connection_type(const std::string & interface_name);
  static std::string read_default_route_interface();
  static std::string read_first_non_loopback_interface();

  static bool read_interface_state(const std::string & interface_name, bool & is_up);
  static bool read_wireless_rssi(const std::string & interface_name, float & rssi_dbm);
  static bool read_link_speed(const std::string & interface_name, float & link_rate_mbps);
  static bool read_network_counters(
    const std::string & interface_name,
    uint64_t & rx_error_count,
    uint64_t & rx_drop_count);
  static bool read_cpu_counters(uint64_t & idle_ticks, uint64_t & total_ticks);
  static bool read_memory_available(uint64_t & memory_available_bytes);

  float smooth_sample(float value, float & state, bool & initialized) const;

  std::string interface_name_;
  std::string connection_type_;
  double ewma_alpha_;
  std::chrono::milliseconds stale_timeout_;

  bool has_previous_network_counters_{false};
  uint64_t previous_rx_error_count_{0};
  uint64_t previous_rx_drop_count_{0};
  std::chrono::steady_clock::time_point previous_network_time_{};

  bool has_previous_cpu_counters_{false};
  uint64_t previous_cpu_idle_ticks_{0};
  uint64_t previous_cpu_total_ticks_{0};

  bool has_smoothed_rssi_{false};
  bool has_smoothed_drop_rate_{false};
  bool has_smoothed_error_rate_{false};
  bool has_smoothed_cpu_{false};
  float smoothed_rssi_dbm_{0.0F};
  float smoothed_drop_rate_{0.0F};
  float smoothed_error_rate_{0.0F};
  float smoothed_cpu_utilization_{0.0F};

  std::chrono::steady_clock::time_point last_successful_sample_time_{};
  bool has_successful_sample_{false};
};

}  // namespace link_assurance_agent

#endif  // LINK_ASSURANCE_AGENT__OS_TELEMETRY_COLLECTOR_HPP_
