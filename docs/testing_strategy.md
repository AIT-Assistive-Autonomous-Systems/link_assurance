# Link Assurance Test Strategy

This document defines the automated test strategy for Link Assurance packages.

## Scope

- `link_assurance_core`
- `link_assurance_agent`
- `link_assurance_station`
- `link_assurance_bringup`
- `link_assurance_visualization`
- `link_assurance_bt`

## Test Pyramid

```mermaid
flowchart TD
  Unit[Unit tests: core and adapters] --> Integration[Launch integration tests]
  Integration --> Quality[Lint and static quality gates]
```

## Tooling

- C++ unit tests: `ament_cmake_gtest`
- Python tests: `pytest`
- Integration tests: `launch_testing` (isolated domain runner)
- Lint/quality checks: `ament_lint_auto`

## Environment Preparation

```bash
source /opt/ros/kilted/setup.bash
colcon build --symlink-install --event-handlers console_direct+
source install/setup.bash
```

## Test Layers

### 1. Core unit tests

Primary files:

- `link_assurance_core/test/test_rolling_statistics.cpp`
- `link_assurance_core/test/test_rtt_probe_manager.cpp`
- `link_assurance_core/test/test_link_state_estimator.cpp`
- `link_assurance_core/test/test_diagnostics_helpers.cpp`

Focus:

- deterministic probe tracking and timeout handling
- rolling metric correctness (RTT/jitter/loss)
- state transition correctness (`CONNECTED/DEGRADED/LOST`, operational states)
- diagnostic mapping correctness

### 2. Adapter unit tests

Primary files:

- `link_assurance_station/test/test_mock_station_service_adapter.cpp`

Focus:

- station adapter enabled/disabled semantics
- station service-driven `OK/FAILED/NOT_CONFIGURED` transitions

### 3. Launch integration tests

Primary files:

- `link_assurance_bringup/test/test_demo_one_agent_launch.py`
- `link_assurance_bringup/test/test_demo_agents_two_launch.py`

Focus:

- end-to-end startup in isolated ROS domains
- expected topic publication for station, agents, snapshot, summary
- clean shutdown behavior under test runner lifecycle

### 4. Visualization tests

Primary file:

- `link_assurance_visualization/tests/test_summary_node.py`

Focus:

- JSON payload shape and serialization
- no-data handling behavior
- deterministic per-agent ordering in output

### 5. BT plugin tests

Primary files:

- `link_assurance_bt/test/utils/test_stale_handling.cpp`
- `link_assurance_bt/test/utils/test_link_health_helpers.cpp`

Focus:

- stale data detection and timeout semantics
- `to_link_state_string` mapping correctness
- subscriber base cache/invalidation behavior

### 6. Quality gates

Typical checks:

- `cpplint`
- `uncrustify`
- `cppcheck` (version-dependent skip possible)
- `flake8`
- `pep257`
- `xmllint`
- `lint_cmake`
- copyright

## Standard Execution

```bash
colcon test --event-handlers console_direct+
colcon test-result --all --verbose
```

## Acceptance Criteria

Change is accepted when:

1. all test suites pass for affected packages
2. no new lint regressions are introduced
3. launch behavior and message contracts remain compatible

## Runtime-Only Validation

Network impairment scenarios based on Linux `tc` remain runtime smoke tests
rather than CI-gated tests to avoid privileged CI requirements and flaky timing.

## Runtime Campaign Validation

Runtime campaign orchestration is integration-specific.

For repository-level validation, use a manual matrix:

1. launch a topology (`agent_count` selection)
2. apply a disturbance scenario (latency, outage, station service failure)
3. capture evidence (`station_health`, `agent health`, `link_quality_summary`)
4. verify detection and recovery conditions
5. repeat across required scenarios/topologies

Companion integration repositories may provide wrapper scripts that automate
these steps. Those wrappers are optional and environment-specific.

Detection guidance for outage/disconnect scenarios:

- treat `/link_assurance/station_health` with `external_link_state: 2` as
  authoritative LOST evidence
- `link_quality_summary.lost_count` is still useful but can remain `0` in some
  valid LOST intervals, so it should not be the sole pass/fail signal

Reference runs from specific demo environments can be tracked in that
environment's workspace documentation.
