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

#ifndef LINK_ASSURANCE_BT__PLUGINS__ACTION__GET_LINK_ASSURANCE_STATUS_ACTION_HPP_
#define LINK_ASSURANCE_BT__PLUGINS__ACTION__GET_LINK_ASSURANCE_STATUS_ACTION_HPP_

#include <chrono>
#include <string>

#include "behaviortree_cpp/action_node.h"
#include "link_assurance_bt/utils/link_health_subscriber_base.hpp"
#include "rclcpp/rclcpp.hpp"

namespace link_assurance_bt
{

/// BT synchronous action that reads the latest LinkHealth into the blackboard.
///
/// This node always returns SUCCESS.  When no message has been received or the
/// cached message is stale, the output ports are filled with sentinel values
/// ("STALE" / "UNKNOWN" / empty strings) so that downstream nodes can inspect
/// them without the tree aborting on a FAILURE from a data-read node.
///
/// Design decision: returning FAILURE here would break normal Sequence / Fallback
/// composition because the tree would abort before the caller can inspect the
/// blackboard outputs.  Callers that need conditional branching on link state
/// should use IsLinkConnected or IsLinkDegradedOrLost instead.
class GetLinkAssuranceStatusAction : public BT::SyncActionNode
{
public:
  GetLinkAssuranceStatusAction(const std::string & name, const BT::NodeConfig & config);

  static BT::PortsList providedPorts();

  BT::NodeStatus tick() override;

private:
  LinkHealthSubscriberBase health_sub_;
  rclcpp::Node::SharedPtr ros_node_;
  std::chrono::milliseconds bt_loop_duration_{100};
};

}  // namespace link_assurance_bt

#endif  // LINK_ASSURANCE_BT__PLUGINS__ACTION__GET_LINK_ASSURANCE_STATUS_ACTION_HPP_
