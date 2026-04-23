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

#ifndef LINK_ASSURANCE_BT__UTILS__LINK_HEALTH_SUBSCRIBER_BASE_HPP_
#define LINK_ASSURANCE_BT__UTILS__LINK_HEALTH_SUBSCRIBER_BASE_HPP_

#include <chrono>
#include <mutex>
#include <optional>
#include <string>

#include "link_assurance_msgs/msg/link_health.hpp"
#include "rclcpp/rclcpp.hpp"

namespace link_assurance_bt
{

/// Reusable subscription helper that caches the latest LinkHealth message
/// and exposes a thread-safe, stale-aware read interface.
///
/// Follows the Nav2 BT plugin pattern: the subscription is pinned to a
/// dedicated MutuallyExclusive callback group whose executor is driven
/// explicitly by the BT node via spin().  This makes the helper correct
/// both inside Nav2's BT navigator (which does not call rclcpp::spin on the
/// shared node) and in standalone showcase runners.
///
/// Intended to be composed (has-a) inside each BT node rather than inherited.
/// The subscription is created lazily on the first call to ensure_subscribed()
/// and is re-created if the topic name changes between BT ticks.
class LinkHealthSubscriberBase
{
public:
  LinkHealthSubscriberBase() = default;

  /// Create (or re-create) the subscription when the topic changes.
  /// Safe to call repeatedly with the same arguments — it is a no-op when the
  /// subscription already exists for the requested topic.
  void ensure_subscribed(
    rclcpp::Node::SharedPtr node,
    const std::string & topic);

  /// Drain pending callbacks for up to @p duration.
  /// Call this at the start of every BT tick before reading the cached message.
  void spin(std::chrono::milliseconds duration);

  /// Return the latest cached message, or std::nullopt if no message has been
  /// received or the cached message is older than @p stale_after_sec seconds
  /// according to @p clock.
  std::optional<link_assurance_msgs::msg::LinkHealth> latest_health(
    rclcpp::Clock::SharedPtr clock,
    double stale_after_sec) const;

  /// True when no message has been received or the most recent message is
  /// older than @p stale_after_sec.
  bool is_stale(
    rclcpp::Clock::SharedPtr clock,
    double stale_after_sec) const;

private:
  void on_health_received(link_assurance_msgs::msg::LinkHealth::SharedPtr msg);

  mutable std::mutex mutex_;
  rclcpp::CallbackGroup::SharedPtr callback_group_;
  rclcpp::executors::SingleThreadedExecutor callback_group_executor_;
  rclcpp::Subscription<link_assurance_msgs::msg::LinkHealth>::SharedPtr sub_;
  std::optional<link_assurance_msgs::msg::LinkHealth> cached_msg_;
  rclcpp::Time last_received_time_{0, 0, RCL_CLOCK_UNINITIALIZED};
  bool has_received_{false};
  std::string current_topic_;
  rclcpp::Node::SharedPtr node_;
};

}  // namespace link_assurance_bt

#endif  // LINK_ASSURANCE_BT__UTILS__LINK_HEALTH_SUBSCRIBER_BASE_HPP_
