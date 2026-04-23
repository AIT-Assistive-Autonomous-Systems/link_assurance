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

#include "link_assurance_core/diagnostics_helpers.hpp"

namespace
{

TEST(DiagnosticsHelpersTest, DiagnosticLevelMatchesLinkState)
{
  link_assurance_msgs::msg::LinkHealth health;

  health.external_link_state = link_assurance_msgs::msg::LinkHealth::CONNECTED;
  EXPECT_EQ(
    link_assurance_core::diagnostic_level_for_health(health),
    diagnostic_msgs::msg::DiagnosticStatus::OK);

  health.external_link_state = link_assurance_msgs::msg::LinkHealth::DEGRADED;
  EXPECT_EQ(
    link_assurance_core::diagnostic_level_for_health(health),
    diagnostic_msgs::msg::DiagnosticStatus::WARN);

  health.external_link_state = link_assurance_msgs::msg::LinkHealth::LOST;
  EXPECT_EQ(
    link_assurance_core::diagnostic_level_for_health(health),
    diagnostic_msgs::msg::DiagnosticStatus::ERROR);
}

TEST(DiagnosticsHelpersTest, DiagnosticMessageMatchesLinkState)
{
  link_assurance_msgs::msg::LinkHealth health;

  health.external_link_state = link_assurance_msgs::msg::LinkHealth::CONNECTED;
  EXPECT_EQ(
    link_assurance_core::diagnostic_message_for_health(health),
    "External link connected");

  health.external_link_state = link_assurance_msgs::msg::LinkHealth::DEGRADED;
  EXPECT_EQ(
    link_assurance_core::diagnostic_message_for_health(health),
    "External link degraded");

  health.external_link_state = link_assurance_msgs::msg::LinkHealth::LOST;
  EXPECT_EQ(
    link_assurance_core::diagnostic_message_for_health(health),
    "External link lost");
}

TEST(DiagnosticsHelpersTest, FillDiagnosticStatusAddsSummaryAndFields)
{
  link_assurance_msgs::msg::LinkHealth health;
  health.header.frame_id = "station";
  health.external_link_state = link_assurance_msgs::msg::LinkHealth::DEGRADED;

  diagnostic_updater::DiagnosticStatusWrapper status;
  link_assurance_core::fill_diagnostic_status(health, status);

  EXPECT_EQ(status.level, diagnostic_msgs::msg::DiagnosticStatus::WARN);
  EXPECT_EQ(status.message, "External link degraded");
  EXPECT_FALSE(status.values.empty());
}

}  // namespace
