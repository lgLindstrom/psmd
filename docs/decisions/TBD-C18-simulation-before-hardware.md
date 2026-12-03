# TBD-C18 – How is PSMD developed before the hardware exists?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

How is PSMD developed before the hardware exists?

## Decision

A simulated `PU` and `MU` behind the same interfaces as the real ones. Everything works simulated before the real MU replaces the simulated backend, and the simulator stays as a backend for tests.
