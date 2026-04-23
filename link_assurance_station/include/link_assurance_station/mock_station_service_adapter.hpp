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

#ifndef LINK_ASSURANCE_STATION__MOCK_STATION_SERVICE_ADAPTER_HPP_
#define LINK_ASSURANCE_STATION__MOCK_STATION_SERVICE_ADAPTER_HPP_

#include "link_assurance_station/station_service_adapter.hpp"

namespace link_assurance_station
{

class MockStationServiceAdapter : public StationServiceAdapter
{
public:
  explicit MockStationServiceAdapter(bool enabled);

  uint8_t state() const override;
  void set_station_watchdog_healthy(bool healthy) override;
  void set_station_auth_token_present(bool present) override;
  bool enabled() const override;

private:
  bool enabled_{false};
  bool watchdog_healthy_{true};
  bool auth_token_present_{true};
};

}  // namespace link_assurance_station

#endif  // LINK_ASSURANCE_STATION__MOCK_STATION_SERVICE_ADAPTER_HPP_
