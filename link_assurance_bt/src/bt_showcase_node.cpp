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

/// Standalone BT showcase node.
///
/// Loads the link_showcase.xml tree, registers the link_assurance_bt plugins,
/// and ticks the tree on a wall timer.  On every tick the node reads
/// blackboard outputs (bt_branch, link_state) and:
///   - logs state transitions to the console
///   - publishes a std_msgs/String JSON status on /link_assurance/bt_showcase/status
///
/// This node does NOT require Nav2 — it is a lightweight BT runner intended
/// to be launched alongside the existing demo to visualise how the BT reacts
/// to link health changes.

#include <chrono>
#include <memory>
#include <string>

#include "ament_index_cpp/get_package_share_directory.hpp"
#include "behaviortree_cpp/bt_factory.h"
#include "behaviortree_cpp/loggers/bt_cout_logger.h"

#include "link_assurance_bt/plugins/action/get_link_assurance_status_action.hpp"
#include "link_assurance_bt/plugins/condition/is_link_connected_condition.hpp"
#include "link_assurance_bt/plugins/condition/is_link_degraded_condition.hpp"
#include "link_assurance_bt/plugins/condition/is_link_degraded_or_lost_condition.hpp"

#include "rclcpp/rclcpp.hpp"
#include "std_msgs/msg/string.hpp"

class BtShowcaseNode : public rclcpp::Node
{
public:
  BtShowcaseNode()
  : Node("bt_showcase_node")
  {
    // Declare parameters with defaults.
    declare_parameter<std::string>("bt_xml_file", "");
    declare_parameter<double>("stale_after", 1.0);
    declare_parameter<double>("tick_rate_hz", 10.0);
    declare_parameter<int>("bt_loop_duration_ms", 100);

    status_pub_ = create_publisher<std_msgs::msg::String>(
      "bt_showcase/status", rclcpp::QoS(20));
  }

  /// Must be called once after make_shared so that shared_from_this() is valid.
  void init()
  {
    setup_tree();
    start_tick_timer();
  }

private:
  // -----------------------------------------------------------------------
  // Tree setup
  // -----------------------------------------------------------------------

  void setup_tree()
  {
    // Register our plugin nodes with the factory.
    factory_.registerNodeType<link_assurance_bt::IsLinkConnectedCondition>(
      "IsLinkConnected");
    factory_.registerNodeType<link_assurance_bt::IsLinkDegradedCondition>(
      "IsLinkDegraded");
    factory_.registerNodeType<link_assurance_bt::IsLinkDegradedOrLostCondition>(
      "IsLinkDegradedOrLost");
    factory_.registerNodeType<link_assurance_bt::GetLinkAssuranceStatusAction>(
      "GetLinkAssuranceStatus");

    // Resolve the BT XML path.
    auto bt_xml = get_parameter("bt_xml_file").as_string();
    if (bt_xml.empty()) {
      // Default: use the installed showcase tree from link_assurance_bt's share.
      bt_xml = ament_index_cpp::get_package_share_directory("link_assurance_bt") +
        "/behavior_trees/link_showcase.xml";
    }

    RCLCPP_INFO(get_logger(), "Loading BT from: %s", bt_xml.c_str());

    // Prepare the blackboard with required entries.
    blackboard_ = BT::Blackboard::create();
    blackboard_->set<rclcpp::Node::SharedPtr>("node", shared_from_this());
    blackboard_->set<double>("stale_after",
      get_parameter("stale_after").as_double());
    // bt_loop_duration: how long each BT node may spin to drain its callbacks.
    // Nav2 reads this from the blackboard; we set it here so our nodes see it.
    const auto bt_loop_ms = get_parameter("bt_loop_duration_ms").as_int();
    blackboard_->set<std::chrono::milliseconds>(
      "bt_loop_duration", std::chrono::milliseconds(bt_loop_ms));
    tree_ = factory_.createTreeFromFile(bt_xml, blackboard_);

    // Re-acquire the authoritative root blackboard after tree creation.
    // BT.CPP v4 may have wrapped or replaced the root blackboard internally;
    // tree_.rootBlackboard() is the canonical reference from this point on.
    blackboard_ = tree_.rootBlackboard();

    // Initialise output keys AFTER createTreeFromFile so they survive any
    // per-port entry registration the framework performs during tree parsing.
    blackboard_->set<std::string>("bt_branch", "INITIALIZING");
    blackboard_->set<std::string>("link_state", "UNKNOWN");
    blackboard_->set<double>("velocity_scale", 1.0);
  }

  void start_tick_timer()
  {
    const double hz = get_parameter("tick_rate_hz").as_double();
    const auto period = std::chrono::duration<double>(1.0 / hz);
    tick_timer_ = create_wall_timer(
      std::chrono::duration_cast<std::chrono::nanoseconds>(period),
      [this]() {tick_tree();});
    RCLCPP_INFO(get_logger(), "BT ticking at %.1f Hz", hz);
  }

  // -----------------------------------------------------------------------
  // Tick loop
  // -----------------------------------------------------------------------

  void tick_tree()
  {
    tree_.tickOnce();

    // Read blackboard outputs.  Use the last-known value as a fallback: on the
    // very first tick the entry may not yet exist if SetBlackboard hasn't fired,
    // and BT.CPP v4 throws RuntimeError from get<T>() in that case.
    std::string branch = prev_branch_.empty() ? "INITIALIZING" : prev_branch_;
    std::string link_state = prev_link_state_.empty() ? "UNKNOWN" : prev_link_state_;
    double velocity_scale = prev_velocity_scale_;
    try {
      branch = blackboard_->get<std::string>("bt_branch");
    } catch (const std::exception &) {}
    try {
      link_state = blackboard_->get<std::string>("link_state");
    } catch (const std::exception &) {}
    try {
      velocity_scale = blackboard_->get<double>("velocity_scale");
    } catch (const std::exception &) {}

    // Log on change.
    if (branch != prev_branch_ || link_state != prev_link_state_ ||
      velocity_scale != prev_velocity_scale_)
    {
      RCLCPP_INFO(
        get_logger(),
        "BT transition: branch=%s  link_state=%s -> %s  velocity_scale=%.2f",
        branch.c_str(),
        prev_link_state_.c_str(), link_state.c_str(),
        velocity_scale);
      prev_branch_ = branch;
      prev_link_state_ = link_state;
      prev_velocity_scale_ = velocity_scale;
    }

    // Publish JSON status on every tick.
    std_msgs::msg::String status_msg;
    status_msg.data =
      "{\"bt_branch\":\"" + branch +
      "\",\"link_state\":\"" + link_state +
      "\",\"velocity_scale\":" + std::to_string(velocity_scale) + "}";
    status_pub_->publish(status_msg);
  }

  // -----------------------------------------------------------------------
  // Helpers
  // -----------------------------------------------------------------------
  // Members
  // -----------------------------------------------------------------------

  BT::BehaviorTreeFactory factory_;
  BT::Blackboard::Ptr blackboard_;
  BT::Tree tree_;

  rclcpp::Publisher<std_msgs::msg::String>::SharedPtr status_pub_;
  rclcpp::TimerBase::SharedPtr tick_timer_;

  std::string prev_branch_;
  std::string prev_link_state_;
  double prev_velocity_scale_{1.0};
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  auto node = std::make_shared<BtShowcaseNode>();
  node->init();
  rclcpp::spin(node);
  rclcpp::shutdown();
  return 0;
}
