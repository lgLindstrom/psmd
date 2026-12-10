# TBD-29 – Which Home Assistant and Matter Server versions run on the test network?

- **Status:** Decided
- **Source:** K1, K3
- **Date:** 2026-12-10

## Question

Which Home Assistant and Matter Server versions run on the test network?

## Decision

Home Assistant **2026.12.0** with the Matter integration and
`matter-server/1.6.1` (`matter.js/0.18.1`). The firmware is verified against
these versions, and they are the ones a test run is expected to use.

The minimum Home Assistant version PSMD supports is not established
(`TBD-47`): a minimum is a support promise, not an observation.

## Why

These are the versions every manual run from M2 (2026-11-26) to M6
(2026-12-09) used, so they are the only ones there is evidence for. Recording
them lets a later run notice that the controller changed, which is what
`TBD-46` depends on.
