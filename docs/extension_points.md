# Extension Points

This document defines adapter seams intended for integration with production
robot and station dependencies.

## Design Principle

Replace adapters, not message contracts:

- keep `link_assurance_msgs` and core state model stable
- map backend-specific health signals into existing adapter interfaces
- preserve diagnostics keys used by operators and dashboards

## Agent-Side Extension Points

### Telemetry Collector Integration

Current default:

- interface: package-local telemetry collector implementation
- source: network/interface and host telemetry used for diagnostics context

Typical production integrations:

- platform-specific NIC and radio telemetry APIs
- system monitor sources for CPU and memory indicators
- custom connectivity metadata for operator diagnostics

### Fallback Reaction Hook

Current default:

- logs link and dependency state transitions only

Typical production integrations:

- mode manager transition (normal -> degraded-safe)
- controlled stop / hold position command
- degraded mission profile activation

## Station-Side Extension Points

### StationServiceAdapter

Current default:

- interface: `StationServiceAdapter`
- implementation: `MockStationServiceAdapter`
- source signals: watchdog healthy, auth token present

Typical production integrations:

- watchdog daemon API
- auth/token validation service
- command/control backend readiness checks

## Recommended Integration Workflow

1. Implement concrete adapter class in package-local source.
2. Keep adapter return values constrained to `NOT_CONFIGURED | OK | FAILED`.
3. Add package parameters for backend endpoint/timeouts.
4. Wire defaults in `link_assurance_bringup/config`.
5. Add or update package unit tests for adapter behavior.
6. Run launch integration tests to validate end-to-end state propagation.
