# link_assurance_agent

Agent-side runtime package for Link Assurance.

## Purpose

`link_assurance_agent` runs on each agent endpoint and is responsible for:

- replying to station probes
- originating outbound probes toward the station
- estimating local link health from RTT, jitter, and QoS events
- publishing per-agent `LinkHealth` and `AgentTelemetry`
- exposing transport-focused diagnostics for the agent link path

## Executable

- `link_assurance_agent_node`

## Runtime Flow

```mermaid
sequenceDiagram
  participant S as Station
  participant A as Agent Node

  S->>A: Probe (station->agent)
  A->>S: ProbeReply
  A->>S: Probe (agent->station)
  S->>A: ProbeReply
  A->>A: Update rolling RTT/jitter + QoS counters
  A->>S: Publish /link_assurance/agents/<node_id>/health
  A->>S: Publish /link_assurance/agents/<node_id>/telemetry
```

## ROS Interfaces

The node runs under the namespace `/link_assurance/agents/<node_id>` (set via
`scripts/start_agent_only.sh` or the launch file).

### Published topics

- `/link_assurance/probe` (`link_assurance_msgs/msg/Probe`)
- `/link_assurance/probe_reply` (`link_assurance_msgs/msg/ProbeReply`)
- `/link_assurance/agents/<node_id>/health` (`link_assurance_msgs/msg/LinkHealth`)
- `/link_assurance/agents/<node_id>/telemetry` (`link_assurance_msgs/msg/AgentTelemetry`)

### Subscribed topics

- `/link_assurance/probe` (`link_assurance_msgs/msg/Probe`)
- `/link_assurance/probe_reply` (`link_assurance_msgs/msg/ProbeReply`)

### Services

- none (agent-side service fault hooks were removed)

## Key Parameters

- `node_id` (default: `agent_1`)
- `station_id` (default: `station`)
- `probe_period_ms`
- `probe_timeout_ms`
- `health_period_ms`
- `stats_window`
- `telemetry_enabled`
- `telemetry_interface`
- `telemetry_period_ms`
- `telemetry_ewma_alpha`
- `telemetry_stale_timeout_ms`
- `threshold.*`

## Package Dependencies

- `rclcpp`
- `std_msgs`
- `diagnostic_updater`
- `link_assurance_msgs`
- `link_assurance_core`

Default parameter values are in:

- `link_assurance_bringup/config/agent_default.yaml`

## Build

```bash
source /opt/ros/kilted/setup.bash
colcon build --packages-select link_assurance_agent
```

## Run Directly

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 run link_assurance_agent link_assurance_agent_node \
  --ros-args --remap __ns:=/link_assurance/agents/agent_1
```

Or use the convenience script (also supports `--with-bt` to co-launch the BT
showcase node):

```bash
./scripts/start_agent_only.sh --node-id agent_1
./scripts/start_agent_only.sh --node-id agent_1 --with-bt
```

## Test

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
colcon test --packages-select link_assurance_agent
colcon test-result --all --verbose
```

## Related Documentation

- `../docs/architecture.md`
- `../docs/extension_points.md`
