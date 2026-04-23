# link_assurance_core

Shared C++ library with transport-agnostic Link Assurance logic.

## Purpose

`link_assurance_core` provides reusable estimation and diagnostics primitives used
by both station and agent nodes.

## Main Components

- `QoSEventMonitor`: normalizes and counts middleware QoS events
- `RTTProbeManager`: probe/reply correlation, timeout tracking, stale reply detection
- `RollingStatistics`: rolling RTT and jitter metrics plus probe counters
- `LinkStateEstimator`: maps input metrics to link/operational states
- `diagnostics_helpers`: conversion helpers for diagnostics output

## State Estimation Concept

```mermaid
flowchart TD
  Inputs[RTT Jitter Timeout QoS Subsystem States] --> Estimator[LinkStateEstimator]
  Estimator --> LinkState[external_link_state]
  Estimator --> OpState[operational_state]
```

## Design Goals

- no dependency on launch-time topology assumptions
- no transport-specific policy hardcoding in core logic
- deterministic behavior under unit tests
- explicit threshold-driven transitions

## Package Dependencies

- `rclcpp`
- `diagnostic_updater`
- `diagnostic_msgs`
- `link_assurance_msgs`

## Build

```bash
source /opt/ros/kilted/setup.bash
colcon build --packages-select link_assurance_core
```

## Test

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
colcon test --packages-select link_assurance_core
colcon test-result --all --verbose
```

## Related Documentation

- `../docs/architecture.md`
- `../docs/testing_strategy.md`
