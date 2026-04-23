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

#include <gtest/gtest.h>

#include "link_assurance_msgs/msg/link_health.hpp"
#include "link_assurance_station/mock_station_service_adapter.hpp"

namespace
{

TEST(MockStationServiceAdapterTest, DisabledAdapterIsNotConfigured)
{
  link_assurance_station::MockStationServiceAdapter adapter(false);

  EXPECT_FALSE(adapter.enabled());
  EXPECT_EQ(adapter.state(), link_assurance_msgs::msg::LinkHealth::NOT_CONFIGURED);
}

TEST(MockStationServiceAdapterTest, EnabledAdapterTracksWatchdogAndAuth)
{
  link_assurance_station::MockStationServiceAdapter adapter(true);

  EXPECT_TRUE(adapter.enabled());
  EXPECT_EQ(adapter.state(), link_assurance_msgs::msg::LinkHealth::OK);

  adapter.set_station_watchdog_healthy(false);
  EXPECT_EQ(adapter.state(), link_assurance_msgs::msg::LinkHealth::FAILED);

  adapter.set_station_watchdog_healthy(true);
  EXPECT_EQ(adapter.state(), link_assurance_msgs::msg::LinkHealth::OK);

  adapter.set_station_auth_token_present(false);
  EXPECT_EQ(adapter.state(), link_assurance_msgs::msg::LinkHealth::FAILED);
}

}  // namespace
