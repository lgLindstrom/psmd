# TBD-16 – Should `Output State` be used, or `Relay State`/`Power State`?

- **Status:** Decided
- **Source:** K6
- **Date:** 2026-12-11

## Question

Should `Output State` be used, or `Relay State`/`Power State`?

## Decision

`Output State`, the term the manual already uses. `Relay State` and
`Power State` are used nowhere.

## Why

It is the term the manual already uses for the state the user toggles, and it
matches Matter's `OnOff`. `Relay` is the physical component, which the
development board does not have (`TBD-C20`) and which stays internal;
`Power` collides with the measured power (`0x0090`, `PowerTopology`). A rename
would reach the manual, the specification, seven test plans and four decided
records without changing anything the user sees.
