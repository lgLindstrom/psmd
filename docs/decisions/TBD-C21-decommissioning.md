# TBD-C21 – How is decommissioning done, and what happens after the last `Fabric` is removed?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

How is decommissioning done, and what happens after the last `Fabric` is removed?

## Decision

`Long Press` in `PAIRING` closes the commissioning window and factory-resets the device: Fabric and Wi-Fi credentials are erased and it restarts in `LOCAL`. When an administrator removes the last `Fabric`, the device opens a commissioning window again, shows `PAIRING` and prints the onboarding code, so it can be paired without a restart. See [`specification.md`](../specification.md) §4.
