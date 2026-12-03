# TBD-12 – Should energy measurement accumulate across a power loss (`Persisted State`)?

- **Status:** Decided
- **Source:** K4

> Moved from the former combined decisions file; no decision date was recorded.

## Question

Should energy measurement accumulate across a power loss (`Persisted State`)?

## Decision

`MU` owns the accumulated energy and keeps its last value across `MC` power-up (`TBD-C22`) and across `MU` own power loss; the simulated `MU` restores it from NVS, the real `MU` persists it itself.
