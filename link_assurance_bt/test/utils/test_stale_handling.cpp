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

#include <chrono>
#include <memory>
#include <thread>

#include "link_assurance_bt/utils/link_health_subscriber_base.hpp"
#include "link_assurance_msgs/msg/link_health.hpp"
#include "rclcpp/rclcpp.hpp"

using LinkHealth = link_assurance_msgs::msg::LinkHealth;

class StaleHandlingTest : public ::testing::Test
{
protected:
  static void SetUpTestSuite()
  {
    rclcpp::init(0, nullptr);
  }

  static void TearDownTestSuite()
  {
    rclcpp::shutdown();
  }

  void SetUp() override
  {
    node_ = std::make_shared<rclcpp::Node>("stale_handling_test_node");
    pub_ = node_->create_publisher<LinkHealth>("/test/health", rclcpp::QoS(20));
  }

  void TearDown() override
  {
    pub_.reset();
    node_.reset();
  }

  /// Spin the node long enough for a message to be delivered.
  void spin_for(std::chrono::milliseconds duration)
  {
    const auto end = std::chrono::steady_clock::now() + duration;
    while (std::chrono::steady_clock::now() < end) {
      rclcpp::spin_some(node_);
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
  }

  /// Spin both the node's default executor and the subscriber's dedicated
  /// callback-group executor so that messages are actually delivered.
  void spin_for(
    link_assurance_bt::LinkHealthSubscriberBase & sub,
    std::chrono::milliseconds duration)
  {
    const auto end = std::chrono::steady_clock::now() + duration;
    while (std::chrono::steady_clock::now() < end) {
      rclcpp::spin_some(node_);
      sub.spin(std::chrono::milliseconds(5));
      std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }
  }

  rclcpp::Node::SharedPtr node_;
  rclcpp::Publisher<LinkHealth>::SharedPtr pub_;
};

// ---------------------------------------------------------------------------
// No message received -> stale
// ---------------------------------------------------------------------------

TEST_F(StaleHandlingTest, NoMessageIsStale)
{
  link_assurance_bt::LinkHealthSubscriberBase sub;
  sub.ensure_subscribed(node_, "/test/health");

  // Give the subscription a moment to match but do not publish anything.
  spin_for(sub, std::chrono::milliseconds(100));

  EXPECT_TRUE(sub.is_stale(node_->get_clock(), 1.0));
  EXPECT_FALSE(sub.latest_health(node_->get_clock(), 1.0).has_value());
}

// ---------------------------------------------------------------------------
// Message within stale window -> valid
// ---------------------------------------------------------------------------

TEST_F(StaleHandlingTest, FreshMessageIsNotStale)
{
  link_assurance_bt::LinkHealthSubscriberBase sub;
  sub.ensure_subscribed(node_, "/test/health");

  // Publish a health message.
  LinkHealth msg;
  msg.external_link_state = LinkHealth::CONNECTED;
  msg.header.frame_id = "test_node";
  pub_->publish(msg);

  // Allow delivery.
  spin_for(sub, std::chrono::milliseconds(200));

  // With a generous stale window the message should be valid.
  EXPECT_FALSE(sub.is_stale(node_->get_clock(), 5.0));
  auto result = sub.latest_health(node_->get_clock(), 5.0);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(result->external_link_state, LinkHealth::CONNECTED);
  EXPECT_EQ(result->header.frame_id, "test_node");
}

// ---------------------------------------------------------------------------
// Message older than stale_after -> stale
// ---------------------------------------------------------------------------

TEST_F(StaleHandlingTest, ExpiredMessageIsStale)
{
  link_assurance_bt::LinkHealthSubscriberBase sub;
  sub.ensure_subscribed(node_, "/test/health");

  LinkHealth msg;
  msg.external_link_state = LinkHealth::DEGRADED;
  pub_->publish(msg);

  spin_for(sub, std::chrono::milliseconds(200));

  // Use a very short stale window so the message is already expired.
  EXPECT_TRUE(sub.is_stale(node_->get_clock(), 0.001));
  EXPECT_FALSE(sub.latest_health(node_->get_clock(), 0.001).has_value());
}

// ---------------------------------------------------------------------------
// Re-subscribe to a different topic
// ---------------------------------------------------------------------------

TEST_F(StaleHandlingTest, ResubscribeOnTopicChange)
{
  link_assurance_bt::LinkHealthSubscriberBase sub;
  sub.ensure_subscribed(node_, "/test/health");

  LinkHealth msg;
  msg.external_link_state = LinkHealth::CONNECTED;
  pub_->publish(msg);
  spin_for(sub, std::chrono::milliseconds(200));
  ASSERT_TRUE(sub.latest_health(node_->get_clock(), 5.0).has_value());

  // Switch to a different topic — cached data should no longer be delivered
  // on the old topic but the subscriber object should still work.
  auto pub2 = node_->create_publisher<LinkHealth>("/test/health2", rclcpp::QoS(20));
  sub.ensure_subscribed(node_, "/test/health2");

  // No message published on the new topic yet.
  spin_for(sub, std::chrono::milliseconds(100));

  // The old cached message is still present but was received on the previous
  // topic.  Because ensure_subscribed does not clear the cache (by design —
  // to avoid a data gap), it should still return the cached value until it
  // goes stale.
  // Publish on the new topic now.
  LinkHealth msg2;
  msg2.external_link_state = LinkHealth::LOST;
  msg2.header.frame_id = "new_topic_node";
  pub2->publish(msg2);
  spin_for(sub, std::chrono::milliseconds(200));

  auto result = sub.latest_health(node_->get_clock(), 5.0);
  ASSERT_TRUE(result.has_value());
  EXPECT_EQ(result->external_link_state, LinkHealth::LOST);
  EXPECT_EQ(result->header.frame_id, "new_topic_node");
}
