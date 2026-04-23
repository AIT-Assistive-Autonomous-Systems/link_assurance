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

#include "link_assurance_core/diagnostics_helpers.hpp"

namespace link_assurance_core
{

int diagnostic_level_for_health(const link_assurance_msgs::msg::LinkHealth & health)
{
  if (health.external_link_state == link_assurance_msgs::msg::LinkHealth::LOST) {
    return diagnostic_msgs::msg::DiagnosticStatus::ERROR;
  }

  if (health.external_link_state == link_assurance_msgs::msg::LinkHealth::DEGRADED) {
    return diagnostic_msgs::msg::DiagnosticStatus::WARN;
  }

  return diagnostic_msgs::msg::DiagnosticStatus::OK;
}

std::string diagnostic_message_for_health(const link_assurance_msgs::msg::LinkHealth & health)
{
  if (health.external_link_state == link_assurance_msgs::msg::LinkHealth::LOST) {
    return "External link lost";
  }

  if (health.external_link_state == link_assurance_msgs::msg::LinkHealth::DEGRADED) {
    return "External link degraded";
  }

  return "External link connected";
}

void fill_diagnostic_status(
  const link_assurance_msgs::msg::LinkHealth & health,
  diagnostic_updater::DiagnosticStatusWrapper & status)
{
  status.summary(diagnostic_level_for_health(health), diagnostic_message_for_health(health));
  status.add("node_id", health.header.frame_id);
  status.add("external_link_state", static_cast<int>(health.external_link_state));
  status.add("station_service_state", static_cast<int>(health.station_service_state));
  status.add("rtt_ms_outbound", health.rtt_ms_outbound);
  status.add("rtt_ms_inbound", health.rtt_ms_inbound);
  status.add("jitter_ms_outbound", health.jitter_ms_outbound);
  status.add("jitter_ms_inbound", health.jitter_ms_inbound);
  status.add("missed_probe_count", health.missed_probe_count);
  status.add("stale_reply_count", health.stale_reply_count);
  status.add("liveliness_loss_count", health.liveliness_loss_count);
  status.add("deadline_miss_count", health.deadline_miss_count);
}

}  // namespace link_assurance_core
