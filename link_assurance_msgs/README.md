# link_assurance_msgs

Shared ROS 2 interface package for Link Assurance.

## Purpose

`link_assurance_msgs` defines the canonical message contract between:

- station runtime
- agent runtime
- visualization adapters
- test and tooling layers

## Message Set

- `Probe.msg`: outbound probe frame with `std_msgs/Header` plus correlation fields
- `ProbeReply.msg`: probe reply with `std_msgs/Header` plus correlation fields
- `LinkHealth.msg`: per-node health estimate and counters with `std_msgs/Header`
- `HealthSnapshot.msg`: station aggregate of known agent health messages with `std_msgs/Header`
- `LinkQualitySummary.msg`: fleet-level rolled-up quality indicators with `std_msgs/Header`
- `AgentTelemetry.msg`: agent host/network telemetry sample with `std_msgs/Header`

## Header Semantics

- `header.stamp` is publish time for all interfaces.
- `header.frame_id` carries the logical source:
  - probe sender for `Probe` and `ProbeReply`
  - reporting node for `AgentTelemetry` and `LinkHealth`
  - station node for `HealthSnapshot` and `LinkQualitySummary`

## Migration Note

- This package now uses `header.stamp` in place of legacy top-level `stamp` fields.

## Contract Stability Guidance

- Treat `LinkHealth.msg` enum values as stable API.
- Prefer additive fields over field removals/renames.
- Update downstream consumers and docs in the same change when extending messages.

## Package Dependencies

- `std_msgs`
- `builtin_interfaces`
- `rosidl_default_generators` (build)
- `rosidl_default_runtime` (exec)

## Build

```bash
source /opt/ros/kilted/setup.bash
colcon build --packages-select link_assurance_msgs
```

## Inspect Interfaces

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 interface list | grep link_assurance_msgs
ros2 interface show link_assurance_msgs/msg/LinkHealth
ros2 interface show link_assurance_msgs/msg/LinkQualitySummary
```

## Related Documentation

- `../docs/architecture.md`
- `../docs/testing_strategy.md`
