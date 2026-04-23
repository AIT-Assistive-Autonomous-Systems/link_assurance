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

#include "link_assurance_bt/plugins/condition/is_link_degraded_condition.hpp"

#include "link_assurance_bt/utils/link_health_helpers.hpp"

namespace link_assurance_bt
{

IsLinkDegradedCondition::IsLinkDegradedCondition(
  const std::string & name,
  const BT::NodeConfig & config)
: BT::ConditionNode(name, config)
{
  ros_node_ = config.blackboard->get<rclcpp::Node::SharedPtr>("node");
  (void)config.blackboard->get("bt_loop_duration", bt_loop_duration_);
}

BT::PortsList IsLinkDegradedCondition::providedPorts()
{
  return {
    BT::InputPort<std::string>(
      "topic", "/link_assurance/station_health", "LinkHealth topic to subscribe"),
    BT::InputPort<double>(
      "stale_after", 1.0, "Seconds before cached data is considered stale"),
    BT::OutputPort<std::string>(
      "link_state", "CONNECTED | DEGRADED | LOST | STALE | UNKNOWN"),
  };
}

BT::NodeStatus IsLinkDegradedCondition::tick()
{
  if (!BT::isStatusActive(status())) {
    (void)config().blackboard->get("bt_loop_duration", bt_loop_duration_);
  }

  const auto topic = getInput<std::string>("topic").value();
  const auto stale_after = getInput<double>("stale_after").value();

  health_sub_.ensure_subscribed(ros_node_, topic);
  health_sub_.spin(bt_loop_duration_);

  auto health = health_sub_.latest_health(ros_node_->get_clock(), stale_after);

  if (!health.has_value()) {
    // Conservative: stale/missing data is NOT treated as degraded here.
    // It falls through to the SAFE_HOLD branch (FAILURE keeps the
    // ReactiveFallback moving to the next sibling).
    setOutput("link_state", std::string("STALE"));
    return BT::NodeStatus::FAILURE;
  }

  const auto link_str = to_link_state_string(health->external_link_state);
  setOutput("link_state", link_str);

  if (is_degraded(health->external_link_state)) {
    return BT::NodeStatus::SUCCESS;
  }

  return BT::NodeStatus::FAILURE;
}

}  // namespace link_assurance_bt
