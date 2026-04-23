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

#include "behaviortree_cpp/bt_factory.h"

#include "link_assurance_bt/plugins/action/get_link_assurance_status_action.hpp"
#include "link_assurance_bt/plugins/condition/is_link_connected_condition.hpp"
#include "link_assurance_bt/plugins/condition/is_link_degraded_condition.hpp"
#include "link_assurance_bt/plugins/condition/is_link_degraded_or_lost_condition.hpp"

BT_REGISTER_NODES(factory)
{
  factory.registerNodeType<link_assurance_bt::IsLinkConnectedCondition>(
    "IsLinkConnected");
  factory.registerNodeType<link_assurance_bt::IsLinkDegradedCondition>(
    "IsLinkDegraded");
  factory.registerNodeType<link_assurance_bt::IsLinkDegradedOrLostCondition>(
    "IsLinkDegradedOrLost");
  factory.registerNodeType<link_assurance_bt::GetLinkAssuranceStatusAction>(
    "GetLinkAssuranceStatus");
}
