# TBD-43 – Which `Operation Mode`s and patterns should `Operation Mode LED0` and `Operation Mode LED1` show?

- **Status:** Decided
- **Source:** K1

## Question

Two LEDs for device status were proposed so the update features (`TBD-41`,
`TBD-42`) can show what the device is doing. Which states do the two LEDs show,
and what do they look like?

## Decision

`Operation Mode LED0` is added as a second LED for `Operation Mode`. Together with
the existing `Operation Mode LED1` it shows the device's `Operation Mode` and its
current activity. `LED2` (`Output State LED`) is unchanged and is outside this
decision.

At `Power-up`, `Operation Mode LED1` fast-blinks for 5 s while
`Operation Mode LED0` shows the mode's pattern: `On` in `LOCAL`, `Off` in
`OPERATIONAL`.

| `Operation Mode` | `Operation Mode LED0` | `Operation Mode LED1` |
|---|---|---|
| `LOCAL` | `On` | `Off` |
| `PAIRING` | `Off` | `Slow Blink` |
| `OPERATIONAL` | `Off` | `On` |
| `IDENTIFY` | `Fast Blink` | `Fast Blink`, in phase with `Operation Mode LED0` |
| `OTA` (`TBD-41`) | `Slow Blink` | `Fast Blink` |
| `OTA-MU` (`TBD-42`) | `Fast Blink` | `Slow Blink` |
| `FEL` | `Inverted Fast Blink` | `Inverted Fast Blink`, for 10 s, then the previous mode's pattern |

"Mode's pattern" means the pair of values in the `LOCAL`, `PAIRING` or
`OPERATIONAL` row above. `PAIRING` is not entered at `Power-up` (`TBD-33`).

The patterns are `Off`, `On`, `Fast Blink` (0.25 s on / 0.25 s off),
`Slow Blink` (1 s on / 1 s off) and `Inverted Fast Blink`. `Inverted Fast Blink`
is `Fast Blink` on both LEDs with a 180° phase shift: one is on when the other is
off.

Precedence: `FEL` > `OTA` > `OTA-MU` > `IDENTIFY` > `Power-up` > the previous
`Operation Mode`. `IDENTIFY` therefore overrides the `PAIRING` blink while it is
active.

The pin for `Operation Mode LED0`, the production board's pin map and whether the function is
present there are outside this decision and remain open in `GAP-02`.
