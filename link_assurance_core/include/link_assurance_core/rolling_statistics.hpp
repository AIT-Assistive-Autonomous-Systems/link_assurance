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

#ifndef LINK_ASSURANCE_CORE__ROLLING_STATISTICS_HPP_
#define LINK_ASSURANCE_CORE__ROLLING_STATISTICS_HPP_

#include <cstddef>
#include <deque>

namespace link_assurance_core
{

class RollingStatistics
{
public:
  explicit RollingStatistics(size_t window_size);

  void add_rtt_sample(double rtt_ms);
  void record_probe_sent();
  void record_probe_missed();

  double average_rtt_ms() const;
  double jitter_ms() const;
  double probe_loss_rate() const;
  size_t sample_count() const;

private:
  size_t window_size_;
  std::deque<double> rtt_window_;
  size_t probes_sent_{0};
  size_t probes_missed_{0};
};

}  // namespace link_assurance_core

#endif  // LINK_ASSURANCE_CORE__ROLLING_STATISTICS_HPP_
