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

#include "link_assurance_core/rolling_statistics.hpp"

#include <cmath>
#include <numeric>

namespace link_assurance_core
{

RollingStatistics::RollingStatistics(size_t window_size)
: window_size_(window_size)
{
}

void RollingStatistics::add_rtt_sample(double rtt_ms)
{
  rtt_window_.push_back(rtt_ms);
  if (rtt_window_.size() > window_size_) {
    rtt_window_.pop_front();
  }
}

void RollingStatistics::record_probe_sent()
{
  ++probes_sent_;
}

void RollingStatistics::record_probe_missed()
{
  ++probes_missed_;
}

double RollingStatistics::average_rtt_ms() const
{
  if (rtt_window_.empty()) {
    return 0.0;
  }

  const double sum = std::accumulate(rtt_window_.begin(), rtt_window_.end(), 0.0);
  return sum / static_cast<double>(rtt_window_.size());
}

double RollingStatistics::jitter_ms() const
{
  if (rtt_window_.size() < 2) {
    return 0.0;
  }

  const double mean = average_rtt_ms();
  double variance = 0.0;
  for (const auto value : rtt_window_) {
    const double delta = value - mean;
    variance += delta * delta;
  }

  variance /= static_cast<double>(rtt_window_.size());
  return std::sqrt(variance);
}

double RollingStatistics::probe_loss_rate() const
{
  if (probes_sent_ == 0) {
    return 0.0;
  }
  return static_cast<double>(probes_missed_) / static_cast<double>(probes_sent_);
}

size_t RollingStatistics::sample_count() const
{
  return rtt_window_.size();
}

}  // namespace link_assurance_core
