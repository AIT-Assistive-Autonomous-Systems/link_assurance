# Architecture

This document describes how Link Assurance components interact at runtime and
how link health transitions are derived.

## Goals

- detect transport degradation and loss quickly
- separate transport health from station-service readiness
- expose both raw counters and derived states for operations
- keep policy/estimation logic transport-agnostic

## Runtime Topology

```mermaid
flowchart LR
  subgraph Runtime
    Station[link_assurance_station]
    Agent1[link_assurance_agent agent_1..N]
    Viz[link_assurance_visualization]
  end

  subgraph Shared
    Core[link_assurance_core]
    Msgs[link_assurance_msgs]
  end

  Station <--> |Probe / ProbeReply| Agent1
  Agent1 --> |LinkHealth + AgentTelemetry| Station
  Station --> |HealthSnapshot + LinkQualitySummary| Viz
  Agent1 --> |LinkHealth + AgentTelemetry| Viz
  BT[link_assurance_bt] --> |subscribes LinkHealth| Agent1
  BT --> |subscribes LinkHealth| Station

  Station --> Core
  Agent1 --> Core
  Core --> Msgs
```

## Probe And Estimation Cycle

```mermaid
sequenceDiagram
  participant S as Station
  participant A as Agent
  participant E as Estimator

  S->>A: Probe (station->agent)
  A->>S: ProbeReply
  A->>S: Probe (agent->station)
  S->>A: ProbeReply
  S->>E: RTT/jitter + QoS interval counters
  A->>E: RTT/jitter + QoS interval counters
  E-->>S: external_link_state + station_service_state
  E-->>A: external_link_state + station_service_state
```

## State Model

`LinkHealth` currently exposes:

- `external_link_state`: `CONNECTED`, `DEGRADED`, `LOST`
- `station_service_state`: `NOT_CONFIGURED`, `OK`, `FAILED`

`station_service_state` reflects station-side service readiness.
Agent health currently publishes this field as `NOT_CONFIGURED`.

Runtime interpretation notes:

- `station_health.external_link_state` is the authoritative transport state for
  scenario pass/fail decisions (`CONNECTED/DEGRADED/LOST`).
- `link_quality_summary` counters (for example `lost_count`) are useful
  corroborating telemetry but can lag or stay flat during short LOST intervals.

## Fault Injection Paths

```mermaid
flowchart TD
  Netem[Network impairment injection] --> Transport[Probe RTT/Jitter/Loss]
  Disconnect[Transport disconnect injection] --> Transport
  StationSvc[Station service failure injection] --> StationState[station_service_state]

  Transport --> Estimator[LinkStateEstimator]
  StationState --> Estimator
  Estimator --> Health[LinkHealth outputs]
```

## Package Responsibilities

### link_assurance_msgs

Canonical message contracts and enum constants.

### link_assurance_core

Reusable estimation and diagnostics logic, independent of middleware specifics.

### link_assurance_agent

Agent probing, per-agent health publishing, and telemetry collection.

### link_assurance_station

Fleet probing, station health publishing, health snapshot and quality summary aggregation.

### link_assurance_visualization

JSON aggregation stream for dashboards (Foxglove and CLI tooling).

### link_assurance_bt

BehaviorTree.CPP / Nav2 integration adapter.  Exposes `LinkHealth` state as
BT condition nodes (`IsLinkConnected`, `IsLinkDegraded`, `IsLinkDegradedOrLost`)
and a status reader action (`GetLinkAssuranceStatus`).  The showcase tree
(`link_showcase.xml`) implements a three-mode mission policy: full-speed when
CONNECTED, reduced-velocity when DEGRADED, safe-hold when LOST or STALE.
Includes a standalone `bt_showcase_node` for visualising BT reactions to link
changes alongside a running agent or station.

### link_assurance_bringup

Launch orchestration and default runtime parameter wiring.

## Portability Notes

- message contracts and estimator logic are RMW-neutral
- transport migration mainly affects runtime config/QoS tuning
- fault scripts rely on Linux networking primitives (`tc`) for impairment scenarios
