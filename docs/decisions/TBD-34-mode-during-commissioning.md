# TBD-34 – What should `Operation Mode` and the `Operation Mode LED1` show between the commissioning window closing (PASE rendezvous complete) and `CommissioningComplete` setting `OPERATIONAL`?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

What should `Operation Mode` and the `Operation Mode LED1` show between the commissioning window closing (PASE rendezvous complete) and `CommissioningComplete` setting `OPERATIONAL`?

## Decision

Stay in `PAIRING` from the start of commissioning until the outcome: `CommissioningComplete` gives `OPERATIONAL`, and a window close without an armed fail-safe gives `OPERATIONAL` when a `Fabric` remains, otherwise `LOCAL`. The close at PASE alone does not change the mode.
