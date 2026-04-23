# Link Assurance ROS2 Packages Repo


| Distro | RMW | CI State |
|---|---|---|
| Jazzy | `rmw_fastrtps_cpp` | [![CI Jazzy DDS Default](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-jazzy-dds-default.yml/badge.svg?branch=main)](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-jazzy-dds-default.yml) |
| Jazzy | `rmw_zenoh_cpp` | [![CI Jazzy Zenoh](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-jazzy-zenoh.yml/badge.svg?branch=main)](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-jazzy-zenoh.yml) |
| Kilted | `rmw_fastrtps_cpp` | [![CI Kilted DDS Default](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-kilted-dds-default.yml/badge.svg?branch=main)](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-kilted-dds-default.yml) |
| Kilted | `rmw_zenoh_cpp` | [![CI Kilted Zenoh](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-kilted-zenoh.yml/badge.svg?branch=main)](https://github.com/AIT-Assistive-Autonomous-Systems/link_assurance/actions/workflows/ci-kilted-zenoh.yml) |


ROS 2 package repository for Link Assurance.

The repository contains runtime nodes, message contracts, shared estimation
logic, launch integration, and visualization adapters used to monitor link
quality and operational fallback behavior.

## Typical Deployment Architecture (Example)

![Mission control dashboard for connectivity assurance](docs/Concept_Link_Monitoring.drawio.png)

The diagram shows one **typical** way these packages can be composed. It is a
reference example architecture, not a fixed deployment blueprint.

In this example:

1. A mission-control side supervises connectivity for **N robots**.
2. Robot agents publish link-health and telemetry over a potentially unreliable
   transport path.
3. Station-side aggregation computes fleet summary and fallback-relevant state.
4. Operators inspect the system via Foxglove and/or diagnostics tooling.

Package responsibilities in this repository:

| Package | Contains | Role in the architecture |
|---|---|---|
| `link_assurance_msgs` | Shared ROS message contracts and enums | Defines the common interface between station, agents, and visualization |
| `link_assurance_core` | Probe/RTT logic, state estimation, diagnostics helpers | Provides transport-agnostic health computation primitives |
| `link_assurance_agent` | Agent runtime node and telemetry collectors | Produces per-robot health + telemetry, including optional robot-specific monitoring integration |
| `link_assurance_station` | Station runtime node and aggregation logic | Collects per-robot inputs and publishes station/fleet-level health and quality summary |
| `link_assurance_visualization` | Summary adapters for dashboard consumption | Translates runtime health streams into visualization-friendly outputs |
| `link_assurance_bt` | BehaviorTree.CPP / Nav2 integration adapter | Exposes existing `LinkHealth` state to BT condition nodes and blackboard outputs |
| `link_assurance_bringup` | Launch files and default runtime configuration | Assembles the above packages into runnable topologies |



## Supported Baseline

- Ubuntu 24.04
- ROS 2 Kilted
- `rmw_zenoh_cpp` or DDS

## Repository Dependencies

- ROS 2 core (`rclcpp`, `rclpy`, launch tooling)
- diagnostics stack (`diagnostic_updater`, `diagnostic_msgs`)
- custom interfaces (`link_assurance_msgs`)
- selected middleware (`rmw_zenoh_cpp` for the documented baseline)

## Build

```bash
source /opt/ros/kilted/setup.bash
colcon build --symlink-install --event-handlers console_direct+
```

## Test

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
colcon test --event-handlers console_direct+
colcon test-result --all --verbose
```

## Run

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 launch link_assurance_bringup demo_agents.launch.py agent_count:=1
```

## Key Documentation

- `docs/architecture.md`
- `docs/scenarios.md`
- `docs/testing_strategy.md`
- `docs/foxglove.md`
- `docs/extension_points.md`

## Package READMEs

- `link_assurance_msgs/README.md`
- `link_assurance_core/README.md`
- `link_assurance_agent/README.md`
- `link_assurance_station/README.md`
- `link_assurance_bringup/README.md`
- `link_assurance_visualization/README.md`
- `link_assurance_bt/README.md`

## Integration Notes

This repository is standalone: build, test, and run commands above work without
requiring a specific parent workspace repository.

Some deployments maintain companion integration repositories that add
convenience wrappers (bootstrap, orchestration, fault-injection, campaign
automation). Those wrappers are optional and environment-specific.
