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

#include "link_assurance_bt/utils/link_health_helpers.hpp"
#include "link_assurance_msgs/msg/link_health.hpp"

using LinkHealth = link_assurance_msgs::msg::LinkHealth;

// ---------------------------------------------------------------------------
// to_link_state_string
// ---------------------------------------------------------------------------

TEST(LinkHealthHelpers, ConnectedMapsToString)
{
  EXPECT_EQ("CONNECTED", link_assurance_bt::to_link_state_string(LinkHealth::CONNECTED));
}

TEST(LinkHealthHelpers, DegradedMapsToString)
{
  EXPECT_EQ("DEGRADED", link_assurance_bt::to_link_state_string(LinkHealth::DEGRADED));
}

TEST(LinkHealthHelpers, LostMapsToString)
{
  EXPECT_EQ("LOST", link_assurance_bt::to_link_state_string(LinkHealth::LOST));
}

TEST(LinkHealthHelpers, UnknownLinkStateForOutOfRange)
{
  EXPECT_EQ("UNKNOWN", link_assurance_bt::to_link_state_string(42));
  EXPECT_EQ("UNKNOWN", link_assurance_bt::to_link_state_string(255));
}

// ---------------------------------------------------------------------------
// is_connected
// ---------------------------------------------------------------------------

TEST(LinkHealthHelpers, IsConnectedTrue)
{
  EXPECT_TRUE(link_assurance_bt::is_connected(LinkHealth::CONNECTED));
}

TEST(LinkHealthHelpers, IsConnectedFalseForDegraded)
{
  EXPECT_FALSE(link_assurance_bt::is_connected(LinkHealth::DEGRADED));
}

TEST(LinkHealthHelpers, IsConnectedFalseForLost)
{
  EXPECT_FALSE(link_assurance_bt::is_connected(LinkHealth::LOST));
}

TEST(LinkHealthHelpers, IsConnectedFalseForOutOfRange)
{
  EXPECT_FALSE(link_assurance_bt::is_connected(200));
}

// ---------------------------------------------------------------------------
// is_degraded_or_lost
// ---------------------------------------------------------------------------

TEST(LinkHealthHelpers, IsDegradedOrLostTrueForDegraded)
{
  EXPECT_TRUE(link_assurance_bt::is_degraded_or_lost(LinkHealth::DEGRADED));
}

TEST(LinkHealthHelpers, IsDegradedOrLostTrueForLost)
{
  EXPECT_TRUE(link_assurance_bt::is_degraded_or_lost(LinkHealth::LOST));
}

TEST(LinkHealthHelpers, IsDegradedOrLostFalseForConnected)
{
  EXPECT_FALSE(link_assurance_bt::is_degraded_or_lost(LinkHealth::CONNECTED));
}

TEST(LinkHealthHelpers, IsDegradedOrLostFalseForOutOfRange)
{
  EXPECT_FALSE(link_assurance_bt::is_degraded_or_lost(77));
}
