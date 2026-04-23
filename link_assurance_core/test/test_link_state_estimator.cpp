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

#include "link_assurance_core/link_state_estimator.hpp"
#include "link_assurance_msgs/msg/link_health.hpp"

namespace
{

using link_assurance_core::EstimatorConfig;
using link_assurance_core::EstimatorInput;
using link_assurance_core::LinkStateEstimator;

TEST(LinkStateEstimatorTest, HealthyInputIsConnectedAndNormal)
{
  LinkStateEstimator estimator(EstimatorConfig{});
  EstimatorInput input;
  input.avg_rtt_ms = 10.0;
  input.jitter_ms = 2.0;
  input.station_service_state = link_assurance_msgs::msg::LinkHealth::OK;

  const auto output = estimator.estimate(input);

  EXPECT_EQ(output.external_link_state, link_assurance_msgs::msg::LinkHealth::CONNECTED);
}

TEST(LinkStateEstimatorTest, HighRttTriggersDegradedAndRecovering)
{
  LinkStateEstimator estimator(EstimatorConfig{});
  EstimatorInput input;
  input.avg_rtt_ms = 200.0;

  const auto output = estimator.estimate(input);

  EXPECT_EQ(output.external_link_state, link_assurance_msgs::msg::LinkHealth::DEGRADED);
}

TEST(LinkStateEstimatorTest, LostConditionHasPriorityOverDegraded)
{
  LinkStateEstimator estimator(EstimatorConfig{});
  EstimatorInput input;
  input.avg_rtt_ms = 500.0;
  input.unanswered_probe_streak = 5;

  const auto output = estimator.estimate(input);

  EXPECT_EQ(output.external_link_state, link_assurance_msgs::msg::LinkHealth::LOST);
}

TEST(LinkStateEstimatorTest, DependencyFailureForcesFallback)
{
  LinkStateEstimator estimator(EstimatorConfig{});
  EstimatorInput input;
  input.station_service_state = link_assurance_msgs::msg::LinkHealth::FAILED;

  const auto output = estimator.estimate(input);

  EXPECT_EQ(output.external_link_state, link_assurance_msgs::msg::LinkHealth::CONNECTED);
}

TEST(LinkStateEstimatorTest, ServerExtensionFailureForcesFallback)
{
  LinkStateEstimator estimator(EstimatorConfig{});
  EstimatorInput input;
  input.station_service_state = link_assurance_msgs::msg::LinkHealth::FAILED;

  const auto output = estimator.estimate(input);

  EXPECT_EQ(output.external_link_state, link_assurance_msgs::msg::LinkHealth::CONNECTED);
}

TEST(LinkStateEstimatorTest, DetailStringContainsImportantFields)
{
  LinkStateEstimator estimator(EstimatorConfig{});
  EstimatorInput input;
  input.avg_rtt_ms = 12.5;
  input.jitter_ms = 1.5;
  input.unanswered_probe_streak = 2;
  input.stale_reply_count = 3;
  input.liveliness_loss_count = 4;
  input.deadline_miss_count = 5;

  const auto output = estimator.estimate(input);

  EXPECT_NE(output.detail.find("rtt_ms=12.5"), std::string::npos);
  EXPECT_NE(output.detail.find("jitter_ms=1.5"), std::string::npos);
  EXPECT_NE(output.detail.find("unanswered_probe_streak=2"), std::string::npos);
  EXPECT_NE(output.detail.find("stale_reply_count=3"), std::string::npos);
  EXPECT_NE(output.detail.find("liveliness_loss_count=4"), std::string::npos);
  EXPECT_NE(output.detail.find("deadline_miss_count=5"), std::string::npos);
}

}  // namespace
