# TBD-43 – Which states and patterns should `LED0` and `LED1` show?

- **Status:** Decided
- **Source:** K1

## Question

Two LEDs for device status were proposed so the update features (`TBD-41`,
`TBD-42`) can show what the device is doing. Which states do the two LEDs show,
and what do they look like?

## Decision

`LED0` is added as a second LED for `Operation Mode`. Together with the existing
`LED1` (`Operation Mode LED`) it shows the device's `Operation Mode` and its
current activity. `LED2` (`Output State LED`) is unchanged and is outside this
decision.

| Situation | LED0 | LED1 |
|---|---|---|
| `Power-up` (5 s) | The mode's pattern: `Solid` in `LOCAL`, `Off` in `OPERATIONAL` | `Fast Blink` |
| `LOCAL` | `Solid` | `Off` |
| `PAIRING` | `Off` | `Slow Blink` |
| `OPERATIONAL` | `Off` | `Solid` |
| Identify | `Fast Blink` | `Fast Blink`, in phase with LED0 |
| OTA in progress (`TBD-41`) | `Slow Blink` | `Fast Blink` |
| `MU` update in progress (`TBD-42`) | `Fast Blink` | `Slow Blink` |
| Fault / update failed | `Fast Blink`, 180° out of phase with LED1 | `Fast Blink`, 180° out of phase with LED0, for 10 s, then the mode's pattern |

"Mode's pattern" means the pair of values in the `LOCAL`, `PAIRING` or
`OPERATIONAL` row above. `PAIRING` is not entered at `Power-up` (`TBD-33`).

The patterns are `Off`, `Solid`, `Fast Blink` (0.25 s on / 0.25 s off) and
`Slow Blink` (1 s on / 1 s off). `Inverted Fast Blink` is `Fast Blink` on both
LEDs with a 180° phase shift: one is on when the other is off.

Precedence: fault > OTA > `MU` update > Identify > `Power-up` > `Operation Mode`.
Identify therefore overrides the `PAIRING` blink while it is active.

The pin for `LED0`, the production board's pin map and whether the function is
present there are outside this decision and remain open in `GAP-02`.
