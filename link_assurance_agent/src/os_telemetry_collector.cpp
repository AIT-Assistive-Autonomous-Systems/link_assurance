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

#include "link_assurance_agent/os_telemetry_collector.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <limits>
#include <sstream>
#include <string>

namespace link_assurance_agent
{

namespace
{

float nan_float()
{
  return std::numeric_limits<float>::quiet_NaN();
}

std::string trim_copy(const std::string & input)
{
  auto begin = input.begin();
  auto end = input.end();

  while (begin != end && std::isspace(static_cast<unsigned char>(*begin))) {
    ++begin;
  }

  while (begin != end && std::isspace(static_cast<unsigned char>(*(end - 1)))) {
    --end;
  }

  return std::string(begin, end);
}

}  // namespace

OSTelemetryCollector::OSTelemetryCollector(
  std::string interface_name,
  double ewma_alpha,
  std::chrono::milliseconds stale_timeout)
: interface_name_(resolve_interface_name(interface_name)),
  connection_type_(detect_connection_type(interface_name_)),
  ewma_alpha_(std::clamp(ewma_alpha, 0.0, 1.0)),
  stale_timeout_(stale_timeout)
{
}

link_assurance_msgs::msg::AgentTelemetry OSTelemetryCollector::collect(
  const rclcpp::Time & now,
  const std::string & node_id)
{
  link_assurance_msgs::msg::AgentTelemetry telemetry;
  telemetry.header.stamp = now;
  telemetry.header.frame_id = node_id;
  telemetry.interface_name = interface_name_;
  telemetry.connection_type = connection_type_;
  telemetry.interface_up = false;
  telemetry.metrics_valid = false;
  telemetry.wifi_metrics_available = false;
  telemetry.wifi_rssi_dbm = nan_float();
  telemetry.interface_link_rate_mbps = nan_float();
  telemetry.rx_drop_rate_per_sec = nan_float();
  telemetry.rx_error_rate_per_sec = nan_float();
  telemetry.cpu_utilization_pct = nan_float();
  telemetry.memory_available_bytes = 0;
  telemetry.sample_age_ms = 0;

  bool interface_up = false;
  if (read_interface_state(interface_name_, interface_up)) {
    telemetry.interface_up = interface_up;
  }

  if (connection_type_ == "wifi") {
    float rssi_dbm = nan_float();
    if (read_wireless_rssi(interface_name_, rssi_dbm)) {
      telemetry.wifi_metrics_available = true;
      telemetry.wifi_rssi_dbm = smooth_sample(rssi_dbm, smoothed_rssi_dbm_, has_smoothed_rssi_);
    }
  }

  float link_rate_mbps = nan_float();
  if (read_link_speed(interface_name_, link_rate_mbps)) {
    telemetry.interface_link_rate_mbps = link_rate_mbps;
  }

  uint64_t rx_error_count = 0;
  uint64_t rx_drop_count = 0;
  const auto now_steady = std::chrono::steady_clock::now();
  if (read_network_counters(interface_name_, rx_error_count, rx_drop_count)) {
    if (has_previous_network_counters_) {
      const auto elapsed = now_steady - previous_network_time_;
      const double elapsed_sec =
        std::chrono::duration_cast<std::chrono::duration<double>>(elapsed).count();
      if (elapsed_sec > 0.0) {
        const double drop_delta = static_cast<double>(
          rx_drop_count >= previous_rx_drop_count_ ?
          rx_drop_count - previous_rx_drop_count_ : 0U);
        const double error_delta = static_cast<double>(
          rx_error_count >= previous_rx_error_count_ ?
          rx_error_count - previous_rx_error_count_ : 0U);

        telemetry.rx_drop_rate_per_sec = smooth_sample(
          static_cast<float>(drop_delta / elapsed_sec),
          smoothed_drop_rate_,
          has_smoothed_drop_rate_);
        telemetry.rx_error_rate_per_sec = smooth_sample(
          static_cast<float>(error_delta / elapsed_sec),
          smoothed_error_rate_,
          has_smoothed_error_rate_);
      }
    }

    has_previous_network_counters_ = true;
    previous_network_time_ = now_steady;
    previous_rx_drop_count_ = rx_drop_count;
    previous_rx_error_count_ = rx_error_count;
  }

  uint64_t cpu_idle_ticks = 0;
  uint64_t cpu_total_ticks = 0;
  if (read_cpu_counters(cpu_idle_ticks, cpu_total_ticks)) {
    if (has_previous_cpu_counters_ && cpu_total_ticks > previous_cpu_total_ticks_) {
      const uint64_t idle_delta = cpu_idle_ticks - previous_cpu_idle_ticks_;
      const uint64_t total_delta = cpu_total_ticks - previous_cpu_total_ticks_;
      if (total_delta > 0U) {
        const double busy_pct =
          (1.0 - static_cast<double>(idle_delta) / static_cast<double>(total_delta)) * 100.0;
        telemetry.cpu_utilization_pct = smooth_sample(
          static_cast<float>(busy_pct),
          smoothed_cpu_utilization_,
          has_smoothed_cpu_);
      }
    }

    has_previous_cpu_counters_ = true;
    previous_cpu_idle_ticks_ = cpu_idle_ticks;
    previous_cpu_total_ticks_ = cpu_total_ticks;
  }

  uint64_t memory_available_bytes = 0;
  if (read_memory_available(memory_available_bytes)) {
    telemetry.memory_available_bytes = memory_available_bytes;
  }

  const bool has_numeric_rates =
    !std::isnan(telemetry.rx_drop_rate_per_sec) &&
    !std::isnan(telemetry.rx_error_rate_per_sec);
  const bool has_cpu = !std::isnan(telemetry.cpu_utilization_pct);
  if (telemetry.interface_up && has_numeric_rates && has_cpu &&
    telemetry.memory_available_bytes > 0U)
  {
    telemetry.metrics_valid = true;
    has_successful_sample_ = true;
    last_successful_sample_time_ = now_steady;
  }

  if (has_successful_sample_) {
    const auto age = now_steady - last_successful_sample_time_;
    telemetry.sample_age_ms = static_cast<uint32_t>(
      std::chrono::duration_cast<std::chrono::milliseconds>(age).count());
    if (age > stale_timeout_) {
      telemetry.metrics_valid = false;
    }
  }

  return telemetry;
}

std::string OSTelemetryCollector::resolve_interface_name(const std::string & requested_interface)
{
  if (!requested_interface.empty() && requested_interface != "auto") {
    return requested_interface;
  }

  const auto default_iface = read_default_route_interface();
  if (!default_iface.empty()) {
    return default_iface;
  }

  const auto first_iface = read_first_non_loopback_interface();
  if (!first_iface.empty()) {
    return first_iface;
  }

  return "lo";
}

std::string OSTelemetryCollector::detect_connection_type(const std::string & interface_name)
{
  if (interface_name == "lo") {
    return "loopback";
  }

  std::error_code error;
  const auto wireless_path = std::filesystem::path("/sys/class/net") / interface_name / "wireless";
  if (std::filesystem::exists(wireless_path, error)) {
    return "wifi";
  }

  const auto iface_path = std::filesystem::path("/sys/class/net") / interface_name;
  if (std::filesystem::exists(iface_path, error)) {
    return "ethernet";
  }

  return "unknown";
}

std::string OSTelemetryCollector::read_default_route_interface()
{
  std::ifstream file("/proc/net/route");
  if (!file.is_open()) {
    return "";
  }

  std::string line;
  std::getline(file, line);

  while (std::getline(file, line)) {
    std::istringstream stream(line);
    std::string iface;
    std::string destination;
    std::string gateway;
    std::string flags;
    if (!(stream >> iface >> destination >> gateway >> flags)) {
      continue;
    }
    if (destination == "00000000") {
      return iface;
    }
  }

  return "";
}

std::string OSTelemetryCollector::read_first_non_loopback_interface()
{
  std::ifstream file("/proc/net/dev");
  if (!file.is_open()) {
    return "";
  }

  std::string line;
  std::getline(file, line);
  std::getline(file, line);

  while (std::getline(file, line)) {
    const auto colon_pos = line.find(':');
    if (colon_pos == std::string::npos) {
      continue;
    }

    const auto iface = trim_copy(line.substr(0, colon_pos));
    if (!iface.empty() && iface != "lo") {
      return iface;
    }
  }

  return "";
}

bool OSTelemetryCollector::read_interface_state(const std::string & interface_name, bool & is_up)
{
  const std::string path = "/sys/class/net/" + interface_name + "/operstate";
  std::ifstream file(path);
  if (!file.is_open()) {
    return false;
  }

  std::string state;
  std::getline(file, state);
  state = trim_copy(state);
  is_up = (state == "up");
  return true;
}

bool OSTelemetryCollector::read_wireless_rssi(const std::string & interface_name, float & rssi_dbm)
{
  std::ifstream file("/proc/net/wireless");
  if (!file.is_open()) {
    return false;
  }

  std::string line;
  while (std::getline(file, line)) {
    if (line.find(interface_name + ":") == std::string::npos) {
      continue;
    }

    std::replace(line.begin(), line.end(), ':', ' ');
    std::replace(line.begin(), line.end(), '.', ' ');

    std::istringstream stream(line);
    std::string iface;
    unsigned int status = 0;
    float link_quality = 0.0F;
    float level = 0.0F;
    float noise = 0.0F;

    if (stream >> iface >> status >> link_quality >> level >> noise) {
      (void)link_quality;
      (void)noise;
      rssi_dbm = level;
      return true;
    }
  }

  return false;
}

bool OSTelemetryCollector::read_link_speed(
  const std::string & interface_name,
  float & link_rate_mbps)
{
  const std::string path = "/sys/class/net/" + interface_name + "/speed";
  std::ifstream file(path);
  if (!file.is_open()) {
    return false;
  }

  int speed = -1;
  file >> speed;
  if (!file.good() || speed <= 0) {
    return false;
  }

  link_rate_mbps = static_cast<float>(speed);
  return true;
}

bool OSTelemetryCollector::read_network_counters(
  const std::string & interface_name,
  uint64_t & rx_error_count,
  uint64_t & rx_drop_count)
{
  std::ifstream file("/proc/net/dev");
  if (!file.is_open()) {
    return false;
  }

  std::string line;
  while (std::getline(file, line)) {
    if (line.find(interface_name + ":") == std::string::npos) {
      continue;
    }

    const auto colon_pos = line.find(':');
    if (colon_pos == std::string::npos) {
      return false;
    }

    std::string values_part = line.substr(colon_pos + 1);
    std::istringstream stream(values_part);
    std::array<uint64_t, 16> values{};
    for (size_t index = 0; index < values.size(); ++index) {
      if (!(stream >> values[index])) {
        return false;
      }
    }

    rx_error_count = values[2];
    rx_drop_count = values[3];
    return true;
  }

  return false;
}

bool OSTelemetryCollector::read_cpu_counters(uint64_t & idle_ticks, uint64_t & total_ticks)
{
  std::ifstream file("/proc/stat");
  if (!file.is_open()) {
    return false;
  }

  std::string line;
  if (!std::getline(file, line)) {
    return false;
  }

  std::istringstream stream(line);
  std::string cpu_label;
  uint64_t user = 0;
  uint64_t nice = 0;
  uint64_t system = 0;
  uint64_t idle = 0;
  uint64_t iowait = 0;
  uint64_t irq = 0;
  uint64_t softirq = 0;
  uint64_t steal = 0;

  if (!(stream >> cpu_label >> user >> nice >> system >> idle >> iowait >> irq >> softirq >>
    steal))
  {
    return false;
  }

  if (cpu_label != "cpu") {
    return false;
  }

  idle_ticks = idle + iowait;
  total_ticks = user + nice + system + idle + iowait + irq + softirq + steal;
  return true;
}

bool OSTelemetryCollector::read_memory_available(uint64_t & memory_available_bytes)
{
  std::ifstream file("/proc/meminfo");
  if (!file.is_open()) {
    return false;
  }

  std::string line;
  while (std::getline(file, line)) {
    if (line.rfind("MemAvailable:", 0) != 0) {
      continue;
    }

    std::istringstream stream(line);
    std::string label;
    uint64_t value_kib = 0;
    std::string unit;
    if (stream >> label >> value_kib >> unit) {
      memory_available_bytes = value_kib * 1024ULL;
      return true;
    }
  }

  return false;
}

float OSTelemetryCollector::smooth_sample(float value, float & state, bool & initialized) const
{
  if (!initialized) {
    state = value;
    initialized = true;
    return value;
  }

  state = static_cast<float>(ewma_alpha_ * value + (1.0 - ewma_alpha_) * state);
  return state;
}

}  // namespace link_assurance_agent
