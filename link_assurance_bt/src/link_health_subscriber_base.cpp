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

#include "link_assurance_bt/utils/link_health_subscriber_base.hpp"

#include <functional>

namespace link_assurance_bt
{

void LinkHealthSubscriberBase::ensure_subscribed(
  rclcpp::Node::SharedPtr node,
  const std::string & topic)
{
  if (sub_ && current_topic_ == topic) {
    return;  // already subscribed to the correct topic
  }

  node_ = node;
  current_topic_ = topic;

  // Create a dedicated callback group that is NOT automatically added to the
  // node's default executor.  We drive it manually via callback_group_executor_
  // inside spin() — matching the Nav2 BT condition node pattern.
  callback_group_ = node_->create_callback_group(
    rclcpp::CallbackGroupType::MutuallyExclusive,
    false /* don't add to default executor */);
  callback_group_executor_.add_callback_group(
    callback_group_, node_->get_node_base_interface());

  rclcpp::SubscriptionOptions sub_opts;
  sub_opts.callback_group = callback_group_;

  // QoS(20) RELIABLE / VOLATILE — matches the station publisher.
  sub_ = node_->create_subscription<link_assurance_msgs::msg::LinkHealth>(
    topic,
    rclcpp::QoS(20),
    std::bind(&LinkHealthSubscriberBase::on_health_received, this, std::placeholders::_1),
    sub_opts);
}

void LinkHealthSubscriberBase::spin(std::chrono::milliseconds duration)
{
  callback_group_executor_.spin_all(duration);
}

std::optional<link_assurance_msgs::msg::LinkHealth> LinkHealthSubscriberBase::latest_health(
  rclcpp::Clock::SharedPtr clock,
  double stale_after_sec) const
{
  std::lock_guard<std::mutex> lock(mutex_);
  if (!has_received_) {
    return std::nullopt;
  }

  const auto elapsed = (clock->now() - last_received_time_).seconds();
  if (elapsed > stale_after_sec) {
    return std::nullopt;
  }

  return cached_msg_;
}

bool LinkHealthSubscriberBase::is_stale(
  rclcpp::Clock::SharedPtr clock,
  double stale_after_sec) const
{
  std::lock_guard<std::mutex> lock(mutex_);
  if (!has_received_) {
    return true;
  }
  return (clock->now() - last_received_time_).seconds() > stale_after_sec;
}

void LinkHealthSubscriberBase::on_health_received(
  link_assurance_msgs::msg::LinkHealth::SharedPtr msg)
{
  std::lock_guard<std::mutex> lock(mutex_);
  cached_msg_ = *msg;
  last_received_time_ = node_->get_clock()->now();
  has_received_ = true;
}

}  // namespace link_assurance_bt
