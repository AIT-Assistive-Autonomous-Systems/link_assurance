# link_assurance_bringup

Bringup package for launching and parameterizing the Link Assurance runtime.

## Purpose

`link_assurance_bringup` provides:

- launch composition for station, agent(s), and visualization node
- default parameter files for agent and station nodes
- launch integration tests for one-agent and multi-agent paths

## Launch Entry Point

- `demo_agents.launch.py`
- `demo_bt_showcase.launch.py`

### Launch argument

- `agent_count` (integer, `>= 1`, default `1`)

### Spawn behavior

- one station node (`link_assurance_station`)
- `agent_count` agent nodes (`link_assurance_agent`)
- one visualization summary node (`link_assurance_summary`)
- optional BT showcase node (`bt_showcase_node`) in `demo_bt_showcase.launch.py`

## Parameter Files

- `config/agent_default.yaml`
- `config/station_one_agent.yaml`
- `config/bt_showcase.yaml`

## Package Dependencies

- `launch`
- `launch_ros`
- `link_assurance_agent`
- `link_assurance_station`
- `link_assurance_visualization`
- `link_assurance_bt`

## Build

```bash
source /opt/ros/kilted/setup.bash
colcon build --packages-select link_assurance_bringup
```

## Run

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 launch link_assurance_bringup demo_agents.launch.py agent_count:=3
ros2 launch link_assurance_bringup demo_bt_showcase.launch.py agent_count:=1
```

## Test

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
colcon test --packages-select link_assurance_bringup --event-handlers console_direct+
colcon test-result --all --verbose
```

## Operational Notes

- Increasing `agent_count` increases probe traffic and summary aggregation load.
- Keep `agent_ids` in station parameters aligned with launched agent IDs.

## Related Documentation

- `../docs/architecture.md`
- `../docs/scenarios.md`
