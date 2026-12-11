# TBD-47 – Which is the minimum Home Assistant version PSMD supports?

- **Status:** Decided
- **Source:** K1, K3
- **Date:** 2026-12-11

## Question

Which is the minimum Home Assistant version PSMD supports?

## Decision

Home Assistant **2026.12.0** with the `Matterjs Server` image
`ghcr.io/matter-js/matterjs-server:1.5.2`. That is also the minimum: the
versions the firmware is verified against are the oldest ones supported, and
anything older is untested.

## Why

A minimum version is a support promise, not an observation, so it needs an
owner's decision. The only versions with evidence behind them are the verified
ones (`TBD-29`), and promising less would mean supporting a combination nobody
has run.
