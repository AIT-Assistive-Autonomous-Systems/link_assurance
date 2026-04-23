# link_assurance_visualization

Visualization adapter package for dashboard and operator-facing summaries.

## Purpose

`link_assurance_visualization` converts multiple ROS topic streams into one
compact JSON payload for tools that prefer a single aggregation channel.

## Node

- executable: `link_assurance_summary`
- default node name: `link_assurance_summary`

## ROS Interfaces

### Published

- `/link_assurance/visualization/summary` (`std_msgs/msg/String`)
  - JSON payload with:
    - station health
    - per-agent health list
    - per-agent telemetry list
    - fleet quality summary

### Subscribed

- `/link_assurance/station_health`
- `/link_assurance/health_snapshot`
- `/link_assurance/link_quality_summary`
- dynamically discovered:
  - `/link_assurance/agents/*/health`
  - `/link_assurance/agents/*/telemetry`

## Parameters

- `publish_period_ms` (default: `500`)

## Package Dependencies

- `rclpy`
- `std_msgs`
- `link_assurance_msgs`
- `launch` (exec)
- `launch_ros` (exec)

## Build

```bash
source /opt/ros/kilted/setup.bash
colcon build --packages-select link_assurance_visualization
```

## Run Directly

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 run link_assurance_visualization link_assurance_summary
```

## Quick Check

```bash
ros2 topic echo /link_assurance/visualization/summary --once --full-length
```

## Related Documentation

- `../docs/foxglove.md`
- `../docs/architecture.md`
