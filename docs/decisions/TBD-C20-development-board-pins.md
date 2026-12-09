# TBD-C20 – Which pins does the development board use for the button, the `Operation Mode LED1` and `Output State`?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

Which pins does the development board use for the button, the `Operation Mode LED1` and `Output State`?

## Decision

Button GPIO3, active low, with the button's internal pull-up; `Operation Mode LED1` GPIO2, active high; `Output State` on GPIO1, active high, standing in for the relay. The `Output State LED` is on the `Output State` line and has no pin of its own. The board is chosen with `CONFIG_PSMD_BOARD_DEV`; the production board's pin map is still open (`GAP-02`).
