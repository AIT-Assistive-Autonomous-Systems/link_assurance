# Runtime Scenarios

Operational scenario reference for runtime validation of this repository.

## Safety Notes

- use loopback (`lo`) for local impairment tests when possible
- applying `tc` on active non-test interfaces can disrupt host connectivity
- remove active impairment rules after each scenario (`tc qdisc del ...`)

## Prerequisites

```bash
source /opt/ros/kilted/setup.bash
colcon build --symlink-install --event-handlers console_direct+
source install/setup.bash
```

If using Zenoh middleware, start a router in another terminal:

```bash
ros2 run rmw_zenoh_cpp rmw_zenohd
```

## Baseline Startup

Start one station and one agent:

```bash
source /opt/ros/kilted/setup.bash
source install/setup.bash
ros2 launch link_assurance_bringup demo_agents.launch.py agent_count:=1
```

Quick checks:

```bash
ros2 topic echo /link_assurance/agents/agent_1/health --once --full-length
ros2 topic echo /link_assurance/station_health --once --full-length
ros2 topic echo /link_assurance/link_quality_summary --once --full-length
```

Expected baseline:

- continuous health publication from station and agent
- `external_link_state = CONNECTED`
- station health reports `station_service_state = OK`

## Scenario Matrix

### Network latency/jitter

Direct impairment example (loopback):

```bash
sudo tc qdisc replace dev lo root netem delay 120ms 30ms
```

Expected:

- RTT/jitter increase
- `external_link_state` may transition to `DEGRADED`

### Transport disconnect

Direct impairment example (simulate outage via 100% loss):

```bash
sudo tc qdisc replace dev lo root netem loss 100%
```

Expected:

- missed probe counters increase
- `external_link_state` transitions toward `LOST`
- diagnostics and health counters reflect outage handling

### Station service failure

Direct trigger examples:

```bash
ros2 service call /link_assurance_station/set_station_watchdog_healthy std_srvs/srv/SetBool "{data: false}"
ros2 service call /link_assurance_station/set_station_auth_token_present std_srvs/srv/SetBool "{data: false}"
```

- `station_service_state = FAILED`
- station operational fallback activation

## Recovery Expectation

When timed injections end or scripts are interrupted, system should recover to:

- `external_link_state = CONNECTED`
- station `station_service_state = OK` (agent remains `NOT_CONFIGURED`)

For direct `tc` impairments, remove active netem qdisc with:

```bash
sudo tc qdisc del dev lo root
```

Reset service-based failures with:

```bash
ros2 service call /link_assurance_station/set_station_watchdog_healthy std_srvs/srv/SetBool "{data: true}"
ros2 service call /link_assurance_station/set_station_auth_token_present std_srvs/srv/SetBool "{data: true}"
```

## BT Showcase

Start an agent with the BT showcase node co-located:

```bash
./scripts/start_agent_only.sh --node-id agent_1 --with-bt
```

This launches `bt_showcase_node` in the same namespace as the agent
(`/link_assurance/agents/agent_1`), subscribing to `health` (resolves to
`/link_assurance/agents/agent_1/health`).  BT state transitions are logged to the
console and published as JSON on:

```
/link_assurance/agents/agent_1/bt_showcase/status
```

Inject faults with the standard scripts to observe real-time BT branch changes
(`MISSION_ACTIVE` ↔ `SAFE_HOLD`).

## Automated Campaign Execution

Run a manual matrix by repeating baseline + each disturbance + recovery across
the topologies you care about, and capture evidence (topic snapshots + logs)
per run.

Evidence interpretation for outage/disconnect:

- primary LOST signal: `external_link_state: 2` in
  `/link_assurance/station_health`
- secondary corroboration: `lost_count` in
  `/link_assurance/link_quality_summary`
- do not require `lost_count > 0` as a strict gate when station health already
  reports LOST

Companion integration repositories may provide wrapper scripts for scenario and
campaign orchestration. Those wrappers are deployment-specific and not required
for validating package behavior.

## Diagnostics Validation

```bash
rqt --standalone rqt_robot_monitor
```

Expected:

- both station and agent diagnostics present
- status changes correlate with scenario actions
