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

#include "link_assurance_station/mock_station_service_adapter.hpp"

#include "link_assurance_msgs/msg/link_health.hpp"

namespace link_assurance_station
{

MockStationServiceAdapter::MockStationServiceAdapter(bool enabled)
: enabled_(enabled)
{
}

uint8_t MockStationServiceAdapter::state() const
{
  if (!enabled_) {
    return link_assurance_msgs::msg::LinkHealth::NOT_CONFIGURED;
  }
  if (watchdog_healthy_ && auth_token_present_) {
    return link_assurance_msgs::msg::LinkHealth::OK;
  }
  return link_assurance_msgs::msg::LinkHealth::FAILED;
}

void MockStationServiceAdapter::set_station_watchdog_healthy(bool healthy)
{
  watchdog_healthy_ = healthy;
}

void MockStationServiceAdapter::set_station_auth_token_present(bool present)
{
  auth_token_present_ = present;
}

bool MockStationServiceAdapter::enabled() const
{
  return enabled_;
}

}  // namespace link_assurance_station
