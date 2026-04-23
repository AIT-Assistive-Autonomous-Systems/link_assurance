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

#include "link_assurance_bt/utils/link_health_helpers.hpp"

#include "link_assurance_msgs/msg/link_health.hpp"

namespace link_assurance_bt
{

using LinkHealth = link_assurance_msgs::msg::LinkHealth;

std::string to_link_state_string(uint8_t external_link_state)
{
  switch (external_link_state) {
    case LinkHealth::CONNECTED:
      return "CONNECTED";
    case LinkHealth::DEGRADED:
      return "DEGRADED";
    case LinkHealth::LOST:
      return "LOST";
    default:
      return "UNKNOWN";
  }
}

bool is_connected(uint8_t external_link_state)
{
  return external_link_state == LinkHealth::CONNECTED;
}

bool is_degraded_or_lost(uint8_t external_link_state)
{
  return external_link_state == LinkHealth::DEGRADED ||
         external_link_state == LinkHealth::LOST;
}

bool is_degraded(uint8_t external_link_state)
{
  return external_link_state == LinkHealth::DEGRADED;
}

}  // namespace link_assurance_bt
