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

#include <cstdint>
#include <chrono>
#include <string>

#include "link_assurance_core/rtt_probe_manager.hpp"

namespace
{

rclcpp::Time time_from_ms(int64_t ms)
{
  return rclcpp::Time(ms * 1000000LL, RCL_SYSTEM_TIME);
}

using link_assurance_core::ProbeResult;
using link_assurance_core::RTTProbeManager;

TEST(RTTProbeManagerTest, CreateProbeProducesMonotonicSequenceIds)
{
  RTTProbeManager manager(std::chrono::milliseconds(500));

  const auto first = manager.create_probe(
    "agent_1", "station", 1U, time_from_ms(100));
  const auto second = manager.create_probe(
    "agent_1", "station", 1U, time_from_ms(200));

  EXPECT_EQ(first.sequence_id, 1U);
  EXPECT_EQ(second.sequence_id, 2U);
  EXPECT_EQ(first.initiator_id, "agent_1");
  EXPECT_EQ(first.responder_id, "station");
  EXPECT_EQ(first.header.frame_id, "agent_1");
  EXPECT_EQ(second.header.frame_id, "agent_1");
  EXPECT_FALSE(first.challenge.empty());
}

TEST(RTTProbeManagerTest, MatchingReplyReportsRoundTripTime)
{
  RTTProbeManager manager(std::chrono::milliseconds(500));

  const auto probe = manager.create_probe(
    "station", "agent_1", 0U, time_from_ms(1000));
  const auto reply = manager.create_reply(probe, time_from_ms(1080));
  const ProbeResult result = manager.process_reply(reply, time_from_ms(1080));

  EXPECT_EQ(reply.header.frame_id, "agent_1");
  EXPECT_TRUE(result.matched);
  EXPECT_FALSE(result.stale);
  EXPECT_FALSE(result.timed_out);
  EXPECT_EQ(result.sequence_id, probe.sequence_id);
  EXPECT_NEAR(result.rtt_ms, 80.0, 1e-9);
}

TEST(RTTProbeManagerTest, LateReplyCanBeMatchedButTimedOut)
{
  RTTProbeManager manager(std::chrono::milliseconds(500));

  const auto probe = manager.create_probe(
    "station", "agent_1", 0U, time_from_ms(1000));
  const auto reply = manager.create_reply(probe, time_from_ms(1700));
  const ProbeResult result = manager.process_reply(reply, time_from_ms(1700));

  EXPECT_TRUE(result.matched);
  EXPECT_TRUE(result.timed_out);
  EXPECT_FALSE(result.stale);
  EXPECT_NEAR(result.rtt_ms, 700.0, 1e-9);
}

TEST(RTTProbeManagerTest, UnknownSequenceIsMarkedStale)
{
  RTTProbeManager manager(std::chrono::milliseconds(500));

  auto probe = manager.create_probe(
    "station", "agent_1", 0U, time_from_ms(1000));
  probe.sequence_id = 999U;
  const auto reply = manager.create_reply(probe, time_from_ms(1100));
  const ProbeResult result = manager.process_reply(reply, time_from_ms(1100));

  EXPECT_FALSE(result.matched);
  EXPECT_TRUE(result.stale);
  EXPECT_FALSE(result.timed_out);
  EXPECT_EQ(result.sequence_id, 999U);
}

TEST(RTTProbeManagerTest, ChallengeMismatchIsStaleAndProbeRemoved)
{
  RTTProbeManager manager(std::chrono::milliseconds(500));

  const auto probe = manager.create_probe(
    "station", "agent_1", 0U, time_from_ms(1000));
  auto reply = manager.create_reply(probe, time_from_ms(1100));
  reply.response = "wrong";

  const ProbeResult result = manager.process_reply(reply, time_from_ms(1100));
  EXPECT_TRUE(result.stale);

  // Probe was erased after mismatch, so it must not be returned as timeout later.
  const auto timeouts = manager.collect_timeouts(time_from_ms(3000));
  EXPECT_TRUE(timeouts.empty());
}

TEST(RTTProbeManagerTest, CollectTimeoutsReturnsAndClearsExpiredProbes)
{
  RTTProbeManager manager(std::chrono::milliseconds(250));

  const auto probe1 = manager.create_probe(
    "station", "agent_1", 0U, time_from_ms(0));
  const auto probe2 = manager.create_probe(
    "station", "agent_2", 0U, time_from_ms(10));

  const auto timeouts = manager.collect_timeouts(time_from_ms(500));
  ASSERT_EQ(timeouts.size(), 2U);

  EXPECT_TRUE(timeouts[0].timed_out);
  EXPECT_TRUE(timeouts[1].timed_out);

  const auto second_pass = manager.collect_timeouts(time_from_ms(1000));
  EXPECT_TRUE(second_pass.empty());

  EXPECT_NE(timeouts[0].sequence_id, 0U);
  EXPECT_NE(timeouts[1].sequence_id, 0U);
  EXPECT_TRUE(
    (timeouts[0].sequence_id == probe1.sequence_id ||
    timeouts[0].sequence_id == probe2.sequence_id));
}

}  // namespace
