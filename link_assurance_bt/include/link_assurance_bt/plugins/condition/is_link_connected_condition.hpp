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

#ifndef LINK_ASSURANCE_BT__PLUGINS__CONDITION__IS_LINK_CONNECTED_CONDITION_HPP_
#define LINK_ASSURANCE_BT__PLUGINS__CONDITION__IS_LINK_CONNECTED_CONDITION_HPP_

#include <chrono>
#include <string>

#include "behaviortree_cpp/condition_node.h"
#include "link_assurance_bt/utils/link_health_subscriber_base.hpp"
#include "rclcpp/rclcpp.hpp"

namespace link_assurance_bt
{

/// BT condition node that succeeds when the external link is CONNECTED.
///
/// Subscribes to a configurable LinkHealth topic (default:
/// /link_assurance/station_health) and caches the latest message.
///
/// Returns:
///   SUCCESS  when external_link_state == CONNECTED
///   FAILURE  when DEGRADED, LOST, STALE, or UNKNOWN
///
/// Output ports always carry the semantic string for the current state.
class IsLinkConnectedCondition : public BT::ConditionNode
{
public:
  IsLinkConnectedCondition(const std::string & name, const BT::NodeConfig & config);

  static BT::PortsList providedPorts();

  BT::NodeStatus tick() override;

private:
  LinkHealthSubscriberBase health_sub_;
  rclcpp::Node::SharedPtr ros_node_;
  std::chrono::milliseconds bt_loop_duration_{100};
};

}  // namespace link_assurance_bt

#endif  // LINK_ASSURANCE_BT__PLUGINS__CONDITION__IS_LINK_CONNECTED_CONDITION_HPP_
