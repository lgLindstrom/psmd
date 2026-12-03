# TBD-C23 – Which of the eight measured values are exposed?

- **Status:** Decided
- **Source:** K4

> Moved from the former combined decisions file; no decision date was recorded.

## Question

Which of the eight measured values are exposed?

## Decision

All eight, one Matter attribute each. The seven instantaneous values are in `specification.md` §11 and are reported by M5; energy is reported by M6. Voltage and current use `Voltage` and `ActiveCurrent`, not `RMSVoltage`/`RMSCurrent`, because Home Assistant maps the plain attributes and the simulated values are the mains RMS values.
