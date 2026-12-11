# TBD-46 – Is the serial `IM:ReportData` line the accepted evidence for the 5 s report cadence?

- **Status:** Decided
- **Source:** K3
- **Date:** 2026-12-10

## Question

Home Assistant does not move `last_reported` for an unchanged Matter attribute
value, so the 5 s report cadence cannot be read from Home Assistant as `MV-04`
and `EV-05` assume. Is the serial `IM:ReportData` line the accepted evidence,
and does the behavior depend on the Home Assistant / `Matter Server` version?

## Decision

The serial `IM:ReportData` line is the evidence for the cadence. The 5 s cadence
is a requirement on PSMD (`REQ-N-002`); Home Assistant's entity timestamps are
not evidence, and `MV-04` and `EV-05` say so.

The device side does not depend on the controller version: PSMD sends
`IM:ReportData` every 5000 ms whether or not the value changed. What a
controller does with an unchanged value is outside PSMD.

## Why

Home Assistant's `matter` entity writes state for every `ATTRIBUTE_UPDATED` and
`async_set` moves `last_reported` for an unchanged value, so the integration
could show a cadence – but the unchanged reports are dropped before it, so it
does not. Observed 2026-12-09 on Home Assistant 2026.12.0 with
`ghcr.io/matter-js/matterjs-server:1.5.2` (`TBD-29`).
