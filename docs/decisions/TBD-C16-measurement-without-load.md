# TBD-C16 – Are measured values computed when no `Load` is connected?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

Are measured values computed when no `Load` is connected?

## Decision

Yes. The instantaneous values are then 0; accumulated energy keeps its value. They are reported if the device is in `OPERATIONAL`.
