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

#include "link_assurance_core/rolling_statistics.hpp"

namespace
{

using link_assurance_core::RollingStatistics;

TEST(RollingStatisticsTest, EmptyStatisticsAreZero)
{
  RollingStatistics stats(5);

  EXPECT_EQ(stats.sample_count(), 0U);
  EXPECT_DOUBLE_EQ(stats.average_rtt_ms(), 0.0);
  EXPECT_DOUBLE_EQ(stats.jitter_ms(), 0.0);
  EXPECT_DOUBLE_EQ(stats.probe_loss_rate(), 0.0);
}

TEST(RollingStatisticsTest, RollingWindowDropsOldestSamples)
{
  RollingStatistics stats(3);
  stats.add_rtt_sample(10.0);
  stats.add_rtt_sample(20.0);
  stats.add_rtt_sample(30.0);

  EXPECT_EQ(stats.sample_count(), 3U);
  EXPECT_DOUBLE_EQ(stats.average_rtt_ms(), 20.0);

  stats.add_rtt_sample(40.0);

  EXPECT_EQ(stats.sample_count(), 3U);
  EXPECT_DOUBLE_EQ(stats.average_rtt_ms(), 30.0);
}

TEST(RollingStatisticsTest, JitterMatchesPopulationStandardDeviation)
{
  RollingStatistics stats(3);
  stats.add_rtt_sample(10.0);
  stats.add_rtt_sample(20.0);
  stats.add_rtt_sample(30.0);

  EXPECT_NEAR(stats.jitter_ms(), 8.1649658, 1e-6);
}

TEST(RollingStatisticsTest, ProbeLossRateUsesSentAndMissedCounters)
{
  RollingStatistics stats(5);

  stats.record_probe_sent();
  stats.record_probe_sent();
  stats.record_probe_sent();
  stats.record_probe_missed();

  EXPECT_NEAR(stats.probe_loss_rate(), 1.0 / 3.0, 1e-9);
}

TEST(RollingStatisticsTest, JitterIsZeroForSingleSample)
{
  RollingStatistics stats(5);
  stats.add_rtt_sample(42.0);

  EXPECT_DOUBLE_EQ(stats.jitter_ms(), 0.0);
}

}  // namespace
