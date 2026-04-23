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

#ifndef LINK_ASSURANCE_CORE__DIAGNOSTICS_HELPERS_HPP_
#define LINK_ASSURANCE_CORE__DIAGNOSTICS_HELPERS_HPP_

#include <string>

#include "diagnostic_updater/diagnostic_updater.hpp"
#include "link_assurance_msgs/msg/link_health.hpp"

namespace link_assurance_core
{

int diagnostic_level_for_health(const link_assurance_msgs::msg::LinkHealth & health);
std::string diagnostic_message_for_health(const link_assurance_msgs::msg::LinkHealth & health);

void fill_diagnostic_status(
  const link_assurance_msgs::msg::LinkHealth & health,
  diagnostic_updater::DiagnosticStatusWrapper & status);

}  // namespace link_assurance_core

#endif  // LINK_ASSURANCE_CORE__DIAGNOSTICS_HELPERS_HPP_
