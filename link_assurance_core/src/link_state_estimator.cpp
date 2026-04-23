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

#include "link_assurance_core/link_state_estimator.hpp"

#include <sstream>

#include "link_assurance_msgs/msg/link_health.hpp"

namespace link_assurance_core
{

LinkStateEstimator::LinkStateEstimator(EstimatorConfig config)
: config_(config)
{
}

void LinkStateEstimator::set_config(const EstimatorConfig & config)
{
  config_ = config;
}

EstimatorOutput LinkStateEstimator::estimate(const EstimatorInput & input) const
{
  EstimatorOutput output;

  const bool severe_disconnect =
    input.unanswered_probe_streak >= config_.lost_timeout_streak ||
    input.liveliness_loss_count >= config_.lost_liveliness_count ||
    input.deadline_miss_count >= config_.lost_deadline_count;

  const bool degraded_link =
    input.unanswered_probe_streak >= config_.degraded_timeout_streak ||
    input.avg_rtt_ms >= config_.degraded_rtt_ms ||
    input.jitter_ms >= config_.degraded_jitter_ms ||
    input.stale_reply_count > 0;

  if (severe_disconnect) {
    output.external_link_state = link_assurance_msgs::msg::LinkHealth::LOST;
  } else if (degraded_link) {
    output.external_link_state = link_assurance_msgs::msg::LinkHealth::DEGRADED;
  } else {
    output.external_link_state = link_assurance_msgs::msg::LinkHealth::CONNECTED;
  }

  std::stringstream details;
  details << "rtt_ms=" << input.avg_rtt_ms
          << ", jitter_ms=" << input.jitter_ms
          << ", unanswered_probe_streak=" << input.unanswered_probe_streak
          << ", stale_reply_count=" << input.stale_reply_count
          << ", liveliness_loss_count=" << input.liveliness_loss_count
          << ", deadline_miss_count=" << input.deadline_miss_count;
  output.detail = details.str();

  return output;
}

}  // namespace link_assurance_core
