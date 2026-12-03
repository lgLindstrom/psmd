# TBD-33 – At `Power-up` without a `Fabric`, should PSMD be in `PAIRING` with a slow blink, or should the 900 s window wait for `Long Press` so that `LOCAL` (LED off) always means "not commissionable"?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

At `Power-up` without a `Fabric`, should PSMD be in `PAIRING` with a slow blink, or should the 900 s window wait for `Long Press` so that `LOCAL` (LED off) always means "not commissionable"?

## Decision

A commissioning window is only open in `PAIRING`: it is opened by a `Long Press` (3 min) or when the last `Fabric` is removed, and the window ESP-Matter opens at `Power-up` is closed again. `LOCAL` therefore always means "not pairable", `PAIRING` always slow-blinks, and an unpaired device starts in `LOCAL`.
