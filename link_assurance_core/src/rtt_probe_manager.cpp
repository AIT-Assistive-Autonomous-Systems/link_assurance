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

#include "link_assurance_core/rtt_probe_manager.hpp"

#include <iomanip>
#include <random>
#include <sstream>

namespace link_assurance_core
{

RTTProbeManager::RTTProbeManager(std::chrono::milliseconds timeout)
: timeout_(timeout)
{
}

void RTTProbeManager::set_timeout(std::chrono::milliseconds timeout)
{
  timeout_ = timeout;
}

link_assurance_msgs::msg::Probe RTTProbeManager::create_probe(
  const std::string & initiator_id,
  const std::string & responder_id,
  uint8_t direction,
  const rclcpp::Time & now)
{
  link_assurance_msgs::msg::Probe probe;
  probe.header.stamp = now;
  probe.header.frame_id = initiator_id;
  probe.sequence_id = next_sequence_id_++;
  probe.initiator_id = initiator_id;
  probe.responder_id = responder_id;
  probe.direction = direction;
  probe.challenge = make_challenge();

  pending_[probe.sequence_id] = PendingProbe{now, probe.challenge, direction};
  return probe;
}

link_assurance_msgs::msg::ProbeReply RTTProbeManager::create_reply(
  const link_assurance_msgs::msg::Probe & probe,
  const rclcpp::Time & now) const
{
  link_assurance_msgs::msg::ProbeReply reply;
  reply.header.stamp = now;
  reply.header.frame_id = probe.responder_id;
  reply.sequence_id = probe.sequence_id;
  reply.initiator_id = probe.initiator_id;
  reply.responder_id = probe.responder_id;
  reply.direction = probe.direction;
  reply.response = probe.challenge;
  return reply;
}

ProbeResult RTTProbeManager::process_reply(
  const link_assurance_msgs::msg::ProbeReply & reply,
  const rclcpp::Time & now)
{
  ProbeResult result;
  result.sequence_id = reply.sequence_id;

  auto it = pending_.find(reply.sequence_id);
  if (it == pending_.end()) {
    result.stale = true;
    return result;
  }

  if (it->second.challenge != reply.response) {
    result.stale = true;
    pending_.erase(it);
    return result;
  }

  const auto elapsed_ns = (now - it->second.sent_time).nanoseconds();
  result.rtt_ms = static_cast<double>(elapsed_ns) / 1e6;
  result.matched = true;

  if (elapsed_ns > static_cast<int64_t>(timeout_.count()) * 1000000LL) {
    result.timed_out = true;
  }

  pending_.erase(it);
  return result;
}

std::vector<ProbeResult> RTTProbeManager::collect_timeouts(const rclcpp::Time & now)
{
  std::vector<ProbeResult> results;
  std::vector<uint64_t> erase_ids;

  for (const auto & kv : pending_) {
    const auto elapsed_ns = (now - kv.second.sent_time).nanoseconds();
    if (elapsed_ns > static_cast<int64_t>(timeout_.count()) * 1000000LL) {
      ProbeResult result;
      result.sequence_id = kv.first;
      result.timed_out = true;
      results.push_back(result);
      erase_ids.push_back(kv.first);
    }
  }

  for (const auto seq : erase_ids) {
    pending_.erase(seq);
  }

  return results;
}

std::string RTTProbeManager::make_challenge() const
{
  static thread_local std::mt19937_64 rng{std::random_device{}()};
  const auto value = rng();
  std::stringstream stream;
  stream << std::hex << std::setw(16) << std::setfill('0') << value;
  return stream.str();
}

}  // namespace link_assurance_core
