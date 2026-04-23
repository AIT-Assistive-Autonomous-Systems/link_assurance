# link\_assurance\_bt

BehaviorTree.CPP / Nav2 integration adapter for the Link Assurance health
pipeline.  This package subscribes to existing `LinkHealth` topics published by
`link_assurance_agent` and `link_assurance_station` and exposes that state as
BT condition nodes and blackboard outputs — without duplicating any estimation
or probing logic.

## Dependencies

| Package | Role |
|---|---|
| `link_assurance_msgs` | Canonical `LinkHealth.msg` contract (unchanged) |
| `behaviortree_cpp` | BT.CPP v4 condition / action node base classes |
| `nav2_behavior_tree` | Nav2 BT utilities and blackboard conventions |
| `rclcpp` | ROS 2 node and subscription API |

## Default topic

All nodes default to the **station-level aggregated topic**:

```
/link_assurance/station_health
```

To monitor a specific agent instead, set the `topic` input port to the
per-agent health topic that `link_assurance_agent` publishes:

```
/link_assurance/agents/<agent_id>/health
```

For example:

```xml
<IsLinkConnected topic="/link_assurance/agents/agent_1/health"
                 link_state="{link_state}"/>
```

## BT nodes

### IsLinkConnected

| Port | Direction | Type | Default | Description |
|---|---|---|---|---|
| `topic` | input | `string` | `/link_assurance/station_health` | Health topic |
| `stale_after` | input | `double` | `1.0` | Seconds before data is stale |
| `link_state` | output | `string` | — | `CONNECTED` / `DEGRADED` / `LOST` / `STALE` / `UNKNOWN` |

Returns **SUCCESS** when `external_link_state == CONNECTED`.
Returns **FAILURE** for all other states including stale data.

### IsLinkDegraded

Same ports as `IsLinkConnected`.

Returns **SUCCESS** when `external_link_state == DEGRADED` only.
Returns **FAILURE** for `CONNECTED`, `LOST`, `STALE`, and `UNKNOWN`.

Designed for the middle branch of a three-mode mission policy:
`IsLinkConnected` takes priority (Branch 0); when that fails, `IsLinkDegraded`
checks for exactly DEGRADED (Branch 1); LOST and stale data fall through to
the safe-hold branch (Branch 2).

### IsLinkDegradedOrLost

Same ports as `IsLinkConnected`.

Returns **SUCCESS** when `external_link_state` is `DEGRADED` or `LOST`.
**Stale or missing data also returns SUCCESS** (conservative: triggers
fallback when health is unknown).
Returns **FAILURE** when `CONNECTED`.

### GetLinkAssuranceStatus

| Port | Direction | Type | Default | Description |
|---|---|---|---|---|
| `topic` | input | `string` | `/link_assurance/station_health` | Health topic |
| `stale_after` | input | `double` | `1.0` | Seconds before data is stale |
| `link_state` | output | `string` | — | Current link state string |
| `node_id` | output | `string` | — | Reporting node ID |

**Always returns SUCCESS.**  Writes sentinel values (`"STALE"`, `"UNKNOWN"`,
empty strings) when no data is available.  This node is a pure data reader for
populating the blackboard; use `IsLinkConnected`, `IsLinkDegraded`, or
`IsLinkDegradedOrLost` for conditional branching.

## Blackboard outputs

After any of the above nodes tick, the blackboard keys named by the output
ports contain plain strings.  Downstream BT nodes (or custom actions) can read
them with `getInput<std::string>("link_state")`.

## Nav2 integration

1. Add `link_assurance_bt_plugins` to the `plugin_lib_names` list in your
   `bt_navigator` parameters (see `params/nav2_link_aware_example.yaml`).
2. Reference the link-assurance BT nodes in your navigation behavior tree
   (see `behavior_trees/link_aware_example.xml`).

## Example BT trees

- `behavior_trees/link_aware_example.xml` — station-level health gate with
  normal / fallback branches.
- `behavior_trees/link_aware_agent_example.xml` — same pattern using a
  per-agent health topic.

## Standalone BT Showcase

`bt_showcase_node` is a lightweight standalone runner that loads
`behavior_trees/link_showcase.xml`, ticks the tree at a configurable rate, and
publishes blackboard state as JSON on `bt_showcase/status` (resolved under the
node's namespace).

### Three-mode mission policy

The showcase tree implements a three-branch `ReactiveFallback`:

| Link state | `bt_branch` | `velocity_scale` |
|---|---|---|
| `CONNECTED` | `MISSION_ACTIVE` | `1.0` |
| `DEGRADED` | `MISSION_ACTIVE_REDUCED_VEL` | `0.5` |
| `LOST` / `STALE` | `SAFE_HOLD` | `0.0` |

Transitions happen immediately on the next BT tick after the health state
changes. The `velocity_scale` value is a blackboard double available for
downstream nodes or external consumers — the showcase does not publish velocity
commands itself.

### JSON status output

Every tick the node publishes:

```json
{"bt_branch":"MISSION_ACTIVE","link_state":"CONNECTED","velocity_scale":1.000000}
```

Inject faults to observe transitions:

```bash
./scripts/run_inject_network.sh --profile wifi_congested   # -> MISSION_ACTIVE_REDUCED_VEL
./scripts/run_inject_disconnect.sh                         # -> SAFE_HOLD
```

It can be started alongside any agent using the `--with-bt` flag in
`scripts/start_agent_only.sh`:

```bash
./scripts/start_agent_only.sh --node-id agent_1 --with-bt
```

This starts `bt_showcase_node` in the same namespace as the agent
(`/link_assurance/agents/agent_1`) and subscribes to the agent's own health
topic. In this mode, the status topic resolves to:

```
/link_assurance/agents/agent_1/bt_showcase/status
```

## Building

```bash
source /opt/ros/kilted/setup.bash
cd /path/to/workspace
colcon build --packages-select link_assurance_bt
```

## Testing

```bash
colcon test --packages-select link_assurance_bt
colcon test-result --all --verbose
```
