# Foxglove Guide

Foxglove is the recommended operator view for runtime validation and demos.

## Startup

1. Start router and demo runtime.
2. Start bridge:

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 run foxglove_bridge foxglove_bridge --ros-args -p port:=8765
```

3. Connect Foxglove to `ws://localhost:8765`.

## Prebuilt Layout

This repository includes a reusable layout preset:

Import:

- `docs/foxglove/layouts/connection_health_state.json`

You can also start from this layout and re-export a local variant for your own
deployment conventions.

If Foxglove version compatibility differs, recreate the panel arrangement and
re-export using your local Foxglove release.

## Recommended Topic Set

- `/link_assurance/station_health`
- `/link_assurance/agents/agent_1/health`
- `/link_assurance/health_snapshot`
- `/link_assurance/link_quality_summary`
- `/link_assurance/visualization/summary`
- `/diagnostics`

## Suggested Panels

- timeseries: RTT/jitter fields from station and agent health
- state timeline: `external_link_state`, `station_service_state`
- raw messages: `LinkQualitySummary` and JSON summary topic
- diagnostics summary panel for high-level status

## Validation Checklist

During healthy operation:

- `external_link_state` remains `CONNECTED`
- station health keeps `station_service_state = OK`
- snapshot and summary update continuously

During fault scenarios:

- network impairment drives `DEGRADED` or `LOST`
- station service injection sets `station_service_state` to `FAILED`

## Complementary Tooling

Use rqt diagnostics for quick status verification:

```bash
rqt --standalone rqt_robot_monitor
```
