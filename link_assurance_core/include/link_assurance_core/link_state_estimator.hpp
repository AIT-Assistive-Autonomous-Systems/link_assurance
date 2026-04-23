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

#ifndef LINK_ASSURANCE_CORE__LINK_STATE_ESTIMATOR_HPP_
#define LINK_ASSURANCE_CORE__LINK_STATE_ESTIMATOR_HPP_

#include <cstdint>
#include <string>

namespace link_assurance_core
{

struct EstimatorConfig
{
  double degraded_rtt_ms{120.0};
  double degraded_jitter_ms{40.0};
  uint32_t lost_timeout_streak{5};
  uint32_t degraded_timeout_streak{2};
  uint32_t lost_liveliness_count{1};
  uint32_t lost_deadline_count{3};
};

struct EstimatorInput
{
  double avg_rtt_ms{0.0};
  double jitter_ms{0.0};
  uint32_t unanswered_probe_streak{0};
  uint32_t stale_reply_count{0};
  uint32_t liveliness_loss_count{0};
  uint32_t deadline_miss_count{0};
  uint8_t station_service_state{0};
};

struct EstimatorOutput
{
  uint8_t external_link_state{0};
  std::string detail;
};

class LinkStateEstimator
{
public:
  explicit LinkStateEstimator(EstimatorConfig config);

  void set_config(const EstimatorConfig & config);
  EstimatorOutput estimate(const EstimatorInput & input) const;

private:
  EstimatorConfig config_;
};

}  // namespace link_assurance_core

#endif  // LINK_ASSURANCE_CORE__LINK_STATE_ESTIMATOR_HPP_
