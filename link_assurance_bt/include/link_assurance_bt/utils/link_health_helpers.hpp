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

#ifndef LINK_ASSURANCE_BT__UTILS__LINK_HEALTH_HELPERS_HPP_
#define LINK_ASSURANCE_BT__UTILS__LINK_HEALTH_HELPERS_HPP_

#include <cstdint>
#include <string>

namespace link_assurance_bt
{

/// Convert LinkHealth::external_link_state enum to a human-readable string.
/// Returns "UNKNOWN" for unrecognised values.
std::string to_link_state_string(uint8_t external_link_state);

/// True when external_link_state == CONNECTED.
bool is_connected(uint8_t external_link_state);

/// True when external_link_state is DEGRADED or LOST.
bool is_degraded_or_lost(uint8_t external_link_state);

/// True when external_link_state is DEGRADED only (excludes LOST and STALE).
bool is_degraded(uint8_t external_link_state);

}  // namespace link_assurance_bt

#endif  // LINK_ASSURANCE_BT__UTILS__LINK_HEALTH_HELPERS_HPP_
