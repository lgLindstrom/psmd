# TBD-C21 – How is decommissioning done, and what happens after the last `Fabric` is removed?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

How is decommissioning done, and what happens after the last `Fabric` is removed?

## Decision

`Long Press` in `PAIRING` closes the commissioning window and factory-resets the device: Fabric, Wi-Fi credentials and settings are erased and it restarts in `LOCAL`. When an administrator removes the last `Fabric`, the device opens a commissioning window again, shows `PAIRING` and prints the onboarding code, so it can be paired without a restart. See [`specification.md`](../specification.md) §4.

## Terminology

`Decommissioning` is the controller-side removal of the device from a `Fabric`
and from Home Assistant. `Factory Reset` is the device-side action: `Long Press`
in `PAIRING` erases `Fabric`s, Wi-Fi credentials and settings and restarts in
`LOCAL`. It does not change the firmware version (`TBD-45`).
