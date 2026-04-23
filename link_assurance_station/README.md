# link_assurance_station

Station-side runtime package for Link Assurance.

## Purpose

`link_assurance_station` orchestrates fleet-level link assurance by:

- probing all configured agents
- tracking station-local link metrics
- ingesting agent health and telemetry streams
- publishing station health, fleet snapshot, and quality summary messages
- exposing station service state controls (watchdog/auth)

## Executable

- `link_assurance_station_node`

## Runtime Flow

```mermaid
flowchart LR
    Station[Station Node]
    Agents[Configured Agents]
    Snapshot["/link_assurance/health_snapshot"]
    Summary["/link_assurance/link_quality_summary"]

    Station <--> Agents
    Agents --> Station
    Station --> Snapshot
    Station --> Summary
```

## ROS Interfaces

### Published topics

- `/link_assurance/probe` (`link_assurance_msgs/msg/Probe`)
- `/link_assurance/probe_reply` (`link_assurance_msgs/msg/ProbeReply`)
- `/link_assurance/station_health` (`link_assurance_msgs/msg/LinkHealth`)
- `/link_assurance/health_snapshot` (`link_assurance_msgs/msg/HealthSnapshot`)
- `/link_assurance/link_quality_summary` (`link_assurance_msgs/msg/LinkQualitySummary`)

### Subscribed topics

- `/link_assurance/probe` (`link_assurance_msgs/msg/Probe`)
- `/link_assurance/probe_reply` (`link_assurance_msgs/msg/ProbeReply`)
- `/link_assurance/agents/<agent_id>/health` (`link_assurance_msgs/msg/LinkHealth`)
- `/link_assurance/agents/<agent_id>/telemetry` (`link_assurance_msgs/msg/AgentTelemetry`)

### Services

- `~/set_station_watchdog_healthy` (`std_srvs/srv/SetBool`)
- `~/set_station_auth_token_present` (`std_srvs/srv/SetBool`)

Default resolved service names:

- `/link_assurance_station/set_station_watchdog_healthy`
- `/link_assurance_station/set_station_auth_token_present`

## Key Parameters

- `station_id`
- `agent_ids`
- `probe_period_ms`
- `probe_timeout_ms`
- `health_period_ms`
- `snapshot_period_ms`
- `agent_health_stale_timeout_ms`
- `agent_telemetry_stale_timeout_ms`
- `stats_window`
- `mock_station_service_enabled`
- `threshold.*`

Default values are defined in:

- `link_assurance_bringup/config/station_one_agent.yaml`

## Package Dependencies

- `rclcpp`
- `std_msgs`
- `std_srvs`
- `diagnostic_updater`
- `link_assurance_msgs`
- `link_assurance_core`

## Build

```bash
source /opt/ros/kilted/setup.bash
colcon build --packages-select link_assurance_station
```

## Run Directly

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 run link_assurance_station link_assurance_station_node
```

## Test

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
colcon test --packages-select link_assurance_station
colcon test-result --all --verbose
```

## Related Documentation

- `../docs/architecture.md`
- `../docs/extension_points.md`
