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

#ifndef LINK_ASSURANCE_BT__PLUGINS__CONDITION__IS_LINK_DEGRADED_OR_LOST_CONDITION_HPP_
#define LINK_ASSURANCE_BT__PLUGINS__CONDITION__IS_LINK_DEGRADED_OR_LOST_CONDITION_HPP_

#include <chrono>
#include <string>

#include "behaviortree_cpp/condition_node.h"
#include "link_assurance_bt/utils/link_health_subscriber_base.hpp"
#include "rclcpp/rclcpp.hpp"

namespace link_assurance_bt
{

/// BT condition node that succeeds when the external link is DEGRADED or LOST.
///
/// Stale data is treated conservatively: if no message has been received or
/// the cached message is older than stale_after seconds the node returns
/// SUCCESS (i.e. the link is assumed degraded/lost when health is unknown).
/// This ensures the fallback branch activates when connectivity cannot be
/// confirmed.
///
/// Returns:
///   SUCCESS  when external_link_state is DEGRADED, LOST, STALE, or UNKNOWN
///   FAILURE  when external_link_state is CONNECTED
class IsLinkDegradedOrLostCondition : public BT::ConditionNode
{
public:
  IsLinkDegradedOrLostCondition(const std::string & name, const BT::NodeConfig & config);

  static BT::PortsList providedPorts();

  BT::NodeStatus tick() override;

private:
  LinkHealthSubscriberBase health_sub_;
  rclcpp::Node::SharedPtr ros_node_;
  std::chrono::milliseconds bt_loop_duration_{100};
};

}  // namespace link_assurance_bt

#endif  // LINK_ASSURANCE_BT__PLUGINS__CONDITION__IS_LINK_DEGRADED_OR_LOST_CONDITION_HPP_
