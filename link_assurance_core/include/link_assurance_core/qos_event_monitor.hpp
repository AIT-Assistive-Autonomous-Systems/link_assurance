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

#ifndef LINK_ASSURANCE_CORE__QOS_EVENT_MONITOR_HPP_
#define LINK_ASSURANCE_CORE__QOS_EVENT_MONITOR_HPP_

#include <cstdint>
#include <functional>
#include <string>

#include "rclcpp/rclcpp.hpp"

namespace link_assurance_core
{

enum class QoSEventType : uint8_t
{
  LIVELINESS_LOSS = 0,
  DEADLINE_MISS = 1,
  MATCHED_GAINED = 2,
  MATCHED_LOST = 3
};

struct QoSEvent
{
  QoSEventType type;
  uint32_t total_count;
  std::string source;
  rclcpp::Time stamp;
};

class QoSEventMonitor
{
public:
  using EventCallback = std::function<void(const QoSEvent &)>;

  explicit QoSEventMonitor(EventCallback callback);

  rclcpp::SubscriptionOptions make_subscription_options(const std::string & source_name);
  rclcpp::PublisherOptions make_publisher_options(const std::string & source_name);

  void notify_manual_event(
    QoSEventType type, uint32_t total_count,
    const std::string & source_name);

private:
  EventCallback callback_;
};

}  // namespace link_assurance_core

#endif  // LINK_ASSURANCE_CORE__QOS_EVENT_MONITOR_HPP_
