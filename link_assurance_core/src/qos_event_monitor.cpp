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

#include "link_assurance_core/qos_event_monitor.hpp"

#include "rmw/event.h"

namespace link_assurance_core
{

QoSEventMonitor::QoSEventMonitor(EventCallback callback)
: callback_(std::move(callback))
{
}

rclcpp::SubscriptionOptions QoSEventMonitor::make_subscription_options(
  const std::string & source_name)
{
  rclcpp::SubscriptionOptions options;

  if (rmw_event_type_is_supported(RMW_EVENT_LIVELINESS_CHANGED)) {
    options.event_callbacks.liveliness_callback = [this,
        source_name](rclcpp::QOSLivelinessChangedInfo & info) {
        const auto loss_count = info.alive_count_change < 0 ?
          static_cast<uint32_t>(-info.alive_count_change) : 0U;
        notify_manual_event(QoSEventType::LIVELINESS_LOSS, loss_count, source_name);
      };
  }

  if (rmw_event_type_is_supported(RMW_EVENT_REQUESTED_DEADLINE_MISSED)) {
    options.event_callbacks.deadline_callback = [this,
        source_name](rclcpp::QOSDeadlineRequestedInfo & info) {
        notify_manual_event(QoSEventType::DEADLINE_MISS, static_cast<uint32_t>(info.total_count),
          source_name);
      };
  }

  if (rmw_event_type_is_supported(RMW_EVENT_SUBSCRIPTION_MATCHED)) {
    options.event_callbacks.matched_callback = [this, source_name](rclcpp::MatchedInfo & info) {
        if (info.current_count_change >= 0) {
          notify_manual_event(
            QoSEventType::MATCHED_GAINED,
            static_cast<uint32_t>(info.total_count),
            source_name);
        } else {
          notify_manual_event(
            QoSEventType::MATCHED_LOST,
            static_cast<uint32_t>(info.total_count),
            source_name);
        }
      };
  }

  return options;
}

rclcpp::PublisherOptions QoSEventMonitor::make_publisher_options(const std::string & source_name)
{
  rclcpp::PublisherOptions options;

  if (rmw_event_type_is_supported(RMW_EVENT_LIVELINESS_LOST)) {
    options.event_callbacks.liveliness_callback = [this,
        source_name](rclcpp::QOSLivelinessLostInfo & info) {
        notify_manual_event(
          QoSEventType::LIVELINESS_LOSS,
          static_cast<uint32_t>(info.total_count),
          source_name);
      };
  }

  if (rmw_event_type_is_supported(RMW_EVENT_OFFERED_DEADLINE_MISSED)) {
    options.event_callbacks.deadline_callback = [this,
        source_name](rclcpp::QOSDeadlineOfferedInfo & info) {
        notify_manual_event(QoSEventType::DEADLINE_MISS, static_cast<uint32_t>(info.total_count),
          source_name);
      };
  }

  if (rmw_event_type_is_supported(RMW_EVENT_PUBLICATION_MATCHED)) {
    options.event_callbacks.matched_callback = [this, source_name](rclcpp::MatchedInfo & info) {
        if (info.current_count_change >= 0) {
          notify_manual_event(
            QoSEventType::MATCHED_GAINED,
            static_cast<uint32_t>(info.total_count),
            source_name);
        } else {
          notify_manual_event(
            QoSEventType::MATCHED_LOST,
            static_cast<uint32_t>(info.total_count),
            source_name);
        }
      };
  }

  return options;
}

void QoSEventMonitor::notify_manual_event(
  QoSEventType type,
  uint32_t total_count,
  const std::string & source_name)
{
  if (!callback_) {
    return;
  }

  callback_(QoSEvent{type, total_count, source_name, rclcpp::Clock().now()});
}

}  // namespace link_assurance_core
