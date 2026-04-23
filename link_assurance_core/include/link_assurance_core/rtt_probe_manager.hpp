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

#ifndef LINK_ASSURANCE_CORE__RTT_PROBE_MANAGER_HPP_
#define LINK_ASSURANCE_CORE__RTT_PROBE_MANAGER_HPP_

#include <chrono>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "link_assurance_msgs/msg/probe.hpp"
#include "link_assurance_msgs/msg/probe_reply.hpp"
#include "rclcpp/rclcpp.hpp"

namespace link_assurance_core
{

struct ProbeResult
{
  bool matched{false};
  bool stale{false};
  bool timed_out{false};
  uint64_t sequence_id{0};
  double rtt_ms{0.0};
};

class RTTProbeManager
{
public:
  explicit RTTProbeManager(std::chrono::milliseconds timeout);

  void set_timeout(std::chrono::milliseconds timeout);

  link_assurance_msgs::msg::Probe create_probe(
    const std::string & initiator_id,
    const std::string & responder_id,
    uint8_t direction,
    const rclcpp::Time & now);

  link_assurance_msgs::msg::ProbeReply create_reply(
    const link_assurance_msgs::msg::Probe & probe,
    const rclcpp::Time & now) const;

  ProbeResult process_reply(
    const link_assurance_msgs::msg::ProbeReply & reply,
    const rclcpp::Time & now);

  std::vector<ProbeResult> collect_timeouts(const rclcpp::Time & now);

private:
  struct PendingProbe
  {
    rclcpp::Time sent_time;
    std::string challenge;
    uint8_t direction;
  };

  uint64_t next_sequence_id_{1};
  std::chrono::milliseconds timeout_;
  std::unordered_map<uint64_t, PendingProbe> pending_;

  std::string make_challenge() const;
};

}  // namespace link_assurance_core

#endif  // LINK_ASSURANCE_CORE__RTT_PROBE_MANAGER_HPP_
