# Specification – PSMD

**Power Switch and Measurement Device (PSMD)**

> Related: [`questions.md`](questions.md), [`decisions/`](decisions/README.md),
> [`manual.md`](manual.md), [`glossary.md`](glossary.md)

> **Owner:** operation modes, button, LEDs, `Power-up`, measurement,
> requirements, architecture, data model, Matter integration and build
> environment.
> **Read when needed:** [`questions.md`](questions.md) and
> [`decisions/`](decisions/README.md) for open questions and
> unknown values, and
> [`lookup/matter-1.6/INDEX.md`](lookup/matter-1.6/INDEX.md) for the Matter
> extracts (search there, do not read the whole text files).

## 1. Purpose

This document specifies PSMD: software behavior (§3–9), requirements with
acceptance criteria (§10) and the overall structure of the software (§2,
§11–15) – components, responsibilities, data flows, data model and the
integration with Matter and Home Assistant.

The document describes the firmware for the **Matter Controller (MC)** and the
interface to the **Measurement Unit (MU)**.

[`manual.md`](manual.md) owns the behavior: it describes what PSMD does from the
user's point of view, and this document is derived from it. The `Manual` column
in the behavior tables (§3–10) shows which part of the manual each behavior comes
from. Behavior the manual states and this document lacks is a gap: it is
recorded in [`questions.md`](questions.md) and added here.

The document describes the **intended architecture**. Exact implementation,
software version and hardware target are not decided yet. Electrical safety,
mains connectors, environment and technical data are not specified here; they
are in [`hardware.md`](hardware.md).

## 2. System overview

PSMD is a Matter device that switches an `Output` and measures the connected
`Load`. The device can be used standalone in `LOCAL` or through a `Fabric` in
Home Assistant.

PSMD consists of three functional units:

| Unit | Abbreviation | Task |
|---|---|---|
| **Matter Controller** | `MC` | Handles the interface to Home Assistant through the Matter protocol. |
| **Measurement Unit** | `MU` | Performs the measurement. |
| **Power Unit** | `PU` | Is the interface to the input and output signals. |

`MC` and `MU` communicate over an I2C channel and over direct signals.

```mermaid
flowchart LR
    Load[Load] --- PSMD[PSMD]
    PSMD -- Matter --> MS[Matterjs Server]
    MS --- HA[Home Assistant]
```

PSMD is responsible for:

- switching `Output State` (`ON`/`OFF`),
- measuring voltage, current and power, and reporting them in `OPERATIONAL`,
- handling `Operation Mode` and local operation,
- storing the configuration and state that `Power-up` requires,
- working without a cloud service or an internet connection in `LOCAL`, sending
  no data outside the local network (`TBD-C15`).

Home Assistant and the `Matterjs Server` are outside PSMD and are responsible for
`Commissioning`, automations and the user interface.

## 3. Operation Modes

| `Operation Mode` | Description | `Operation Mode LED0` | `Operation Mode LED1` | Manual |
|---|---|---|---|---|
| **`LOCAL`** | Default mode at the first `Power-up`. No connection to Home Assistant. `Short Press` toggles `Output State`. | `On`, also during the 5 s `Power-up` blink. | Fast blink for 5 s at `Power-up`, then `Off`. | [manual.md §6.1](manual.md) |
| **`PAIRING`** | A commissioning window is open: after a `Long Press`, or when the last `Fabric` is removed. The device is available for Matter `Commissioning`. `Short Press` has no effect. | `Off` | `Slow Blink`. | [manual.md §6.1](manual.md) |
| **`OPERATIONAL`** | The device belongs to a `Fabric` and can be controlled from Home Assistant. `Short Press` toggles `Output State`. | `Off`, also during the 5 s `Power-up` blink. | Fast blink for 5 s at `Power-up`, then `On`. | [manual.md §6.1](manual.md) |
| **`IDENTIFY`** | Transient mode while a Matter Identify request is active; both mode LEDs `Fast Blink` in phase. | `Fast Blink` | `Fast Blink`, in phase with `Operation Mode LED0` | [manual.md §6.7](manual.md) |
| **`OTA`** | Transient mode while a Matter OTA image is downloaded or applied (`TBD-41`). | `Slow Blink` | `Fast Blink` | [manual.md §7.1](manual.md) |
| **`OTA-MU`** | Transient mode while the `MU` is updated (`TBD-42`). | `Fast Blink` | `Slow Blink` | [manual.md §7.2](manual.md) |
| **`FEL`** | Transient fault mode after a fault or failed update; `Inverted Fast Blink` for 10 s, then the previous mode. | `Inverted Fast Blink` | `Inverted Fast Blink` | [manual.md §6.1](manual.md) |

## 4. Transitions

| From | Event | To | Comment | Manual |
|---|---|---|---|---|
| – | `Power-up`, first time | `LOCAL` | Default mode; pairing starts with `Long Press`. | [manual.md §6.1](manual.md) |
| – | `Power-up`, previously connected | `OPERATIONAL` | Behavior when Home Assistant is unreachable is handled by ESP-Matter (`TBD-C13`). | [manual.md §6.1](manual.md) |
| `LOCAL` | `Long Press` | `PAIRING` | | [manual.md §6.1](manual.md) |
| `PAIRING` | Successful `Commissioning` | `OPERATIONAL` | The device is added to a `Fabric`. | [manual.md §6.1](manual.md) |
| `PAIRING` | `Pairing Timeout` or failed connection | `OPERATIONAL` or `LOCAL` | `OPERATIONAL` when a `Fabric` remains, otherwise `LOCAL`. `Pairing Timeout` is 3 min; verification against ESP-Matter/Matter is open (`TBD-C13`). | [manual.md §6.1](manual.md) |
| `PAIRING` | `Long Press` | `LOCAL` | `Factory Reset`: the window closes, the `Fabric`s and the Wi-Fi credentials are erased, and the device restarts in `LOCAL` (`TBD-C21`). | [manual.md §6.1](manual.md) |
| `OPERATIONAL` | The last `Fabric` is removed | `PAIRING` | Controller-side `Decommissioning`: the window opens again and the Wi-Fi credentials are erased (`TBD-C21`, `TBD-36`); the code is read from the label on the device (`TBD-24`). | [manual.md §6.5](manual.md) |
| `OPERATIONAL` | `Long Press` | `PAIRING` | | [manual.md §6.1](manual.md) |

`IDENTIFY`, `OTA`, `OTA-MU` and `FEL` are transient `Operation Mode`s. The device
returns to the mode it had before when the activity ends; `FEL` lasts 10 s. They
do not change `Fabric` or `Output State`.

`Short Press` never changes `Operation Mode`; it only toggles `Output State` in
`LOCAL` and `OPERATIONAL`.

A device can belong to several `Fabric`s (multi-admin), and the `SupportedFabrics`
attribute is mandatory with the range 5–254, so PSMD must support at least five
`Fabric`s and must not delete one it did not create. What a removal of one of
several means for `Operation Mode`, the LEDs and whether the device should be
commissionable again is open (`TBD-32`).

ESP-Matter opens a window at `Power-up` when the device has no `Fabric`; PSMD closes it again, so the device does not advertise for pairing until `Long Press` (`TBD-33`). The window also closes when the PASE session is established,
before `Commissioning` has finished; the mode stays `PAIRING` until
`CommissioningComplete` gives `OPERATIONAL`, and a close without an armed
fail-safe gives `LOCAL` (`TBD-34`).

## 5. Button

| Event | Definition | Behavior | Manual |
|---|---|---|---|
| **`Short Press`** | Press ≤ 3 s. | Toggles `Output State` in `LOCAL` and `OPERATIONAL`. No effect in `PAIRING`. | [manual.md §6.1](manual.md) |
| **`Long Press`** | Press > 3 s. | Changes `Operation Mode` according to the table above. | [manual.md §5.1](manual.md) [manual.md §6.1](manual.md) |
| **`Press Threshold`** | 3 s. | Boundary between `Short Press` and `Long Press`. | [manual.md §6.1](manual.md) |

The production board's debounce and exact reading of the button are not decided
(`GAP-02`). The development board reads the button with a 30 ms debounce and the
GPIO's internal pull-up (`TBD-C20`).

## 6. LEDs

| LED | Role | Manual |
|---|---|---|
| **`Operation Mode LED0`** | Together with `Operation Mode LED1`, shows `Operation Mode` and the current activity. | [manual.md §5.1](manual.md) [manual.md §6.1](manual.md) |
| **`Operation Mode LED1`** | Together with `Operation Mode LED0`, shows `Operation Mode` and the current activity. | [manual.md §5.1](manual.md) [manual.md §6.1](manual.md) |
| **`Output State LED`** (`LED2`) | Mirrors `Output State`: on when `ON`, off when `OFF`, independent of `Operation Mode`. It is on the `Output State` line, so it has no pin of its own. | [manual.md §5.1](manual.md) [manual.md §6.1](manual.md) |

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

| Pattern | Definition |
|---|---|
| **`Fast Blink`** | 0.25 s on / 0.25 s off (2 Hz). |
| **`Slow Blink`** | 1 s on / 1 s off (0.5 Hz). |
| **`On`** | On without blinking. |
| **`Off`** | Not lit. |
| **`Inverted Fast Blink`** | `Fast Blink` on both LEDs with a 180° phase shift: one is on when the other is off. |

Precedence: `FEL` > `OTA` > `OTA-MU` > `IDENTIFY` > `Power-up` > the previous
`Operation Mode`. `Output State LED` is independent of this table. All LEDs are
off when PSMD has no power.

Source: [manual.md §5.1](manual.md), [manual.md §6.1](manual.md), [manual.md §9](manual.md), [`TBD-43`](decisions/TBD-43-led0-and-led1-mode-patterns.md).

The development board has `Operation Mode LED1` and `LED2` (`TBD-C20`). The pin for `Operation Mode LED0` and
the production board's LED pin map are open (`GAP-02`). The `Output State LED`
is on the `Output State` line and has no pin of its own, so it shows the state
and follows the relay; `Output State` is also observed in Home Assistant and in
the log (§14).

## 7. Power-up and persistence

- `Output State` is **always set to `OFF`** at `Power-up` (`Power-loss Recovery`).
  The `OnOff` cluster's `StartUpOnOff` is `Off` (§12).
- `Operation Mode` at `Power-up`: `LOCAL` while the device has no `Fabric` (no
  window is open), otherwise `OPERATIONAL`. Pairing starts with `Long Press`.
- The Wi-Fi credentials are erased when the last `Fabric` is removed
  (`TBD-36`), so the device leaves the network with its last administrator. A
  controller-side removal is not a factory reset; everything else is kept.
- Which other state is `Persisted State` – stored and restored at `Power-up` – is
  not decided; accumulated energy is owned by `MU` (`TBD-C22`).
- `Factory Reset` is the device-side `Long Press` in `PAIRING` (`TBD-C21`):
  `Fabric`s, Wi-Fi credentials and settings are erased and the device restarts
  in `LOCAL`; the firmware version is unchanged (`TBD-45`).

Source: [manual.md §4.2](manual.md), [manual.md §6.1](manual.md), [manual.md §6.2](manual.md).

## 8. Measurement

The `MU` measures continuously on its own `Measurement Interval` and has no
knowledge of `Operation Mode`. `MC` reads the latest sample and reports measured
values only in `OPERATIONAL`; nothing is published in `LOCAL` or `PAIRING`.
Measurement is active also when `Output State` is `OFF`. The instantaneous
values are 0 when no `Load` is connected (`TBD-C16`); accumulated energy keeps
its value.

| Quantity | Type | Status |
|---|---|---|
| Voltage | Instantaneous | Decided as a measured value. |
| Current | Instantaneous | Decided as a measured value. |
| Apparent power | Instantaneous | Decided as a measured value. |
| Active power | Instantaneous | Decided as a measured value. |
| Reactive power | Instantaneous | Decided as a measured value. |
| Phase delay (`phase_delay`) | Instantaneous | Decided as a measured value; reported as `PowerFactor` in percent100ths (`TBD-C10`, `TBD-C19`). |
| Frequency | Instantaneous | Decided as a measured value and exposed (`TBD-C23`). |
| Energy | Accumulated | Decided as a measured value; owned by `MU`. It continues across `MC` power-up and across `MU` power loss (`TBD-12`). Reset from Home Assistant is open (`TBD-38`). |

The measurement is performed by **MU** at a fixed `Measurement Interval` of
**5 s** (`TBD-C11`); all 8 measured values are sampled synchronously (the same
measurement cycle). `MC` reads the latest sample over I2C (`TBD-28`) and
republishes it as Matter attributes, one value per attribute, so that Home
Assistant can use its standard mapping. No custom struct with all values is used
(`TBD-C12`).

`MU` owns the accumulated energy. It continues to count while `MC` is in
`LOCAL` or `PAIRING` or is powered off, so the value read when `OPERATIONAL`
resumes includes that period. `MC` never accumulates or derives energy.

A **measured value** is produced by the `MU`. `MC` never measures or derives
one.

All eight values are reported to Matter (`TBD-C23`): the seven instantaneous
ones as one attribute each (M5), energy as `CumulativeEnergyImported` (M6). The
instantaneous values are reported every 5 s in `OPERATIONAL`, whether or not
they changed. Field names, scaling and the mapping to the Matter attributes are
in §11.

Source: [manual.md §6.3](manual.md).

## 9. Local and external control

- **`LOCAL`:** only `Short Press` controls `Output State`.
- **`OPERATIONAL`:** Home Assistant and `Short Press` can both change
  `Output State`. `Output State LED` always follows the current state.
- **`PAIRING`:** `Output State` keeps its current value; `Short Press` has no
  effect.

Source: [manual.md §6.1](manual.md).

## 10. Requirements and acceptance criteria

Requirements with ID, source, acceptance criterion and traceability to the
specification in this document.

| ID | Requirement | Source | Acceptance criterion | Spec | Manual | Test | Status |
|---|---|---|---|---|---|---|---|
| REQ-F-001 | `Short Press` shall toggle `Output State` in `LOCAL` and `OPERATIONAL`. | K1 | The output toggles on a press ≤ 3 s. | specification.md §5 | [manual.md §5.1](manual.md) [manual.md §6.1](manual.md) | [manual-local-control.md](../test/manual/manual-local-control.md) [button_test.c](../components/psmd_button/test/host/button_test.c) [mode_test.c](../components/psmd_mode/test/host/mode_test.c) [output_test.c](../components/psmd_output/test/host/output_test.c) | Confirmed |
| REQ-F-002 | `Long Press` shall change `Operation Mode` according to the specification. | K1 | `LOCAL`/`OPERATIONAL` → `PAIRING`; `PAIRING` → `LOCAL`. | specification.md §4–5 | [manual.md §5.1](manual.md) [manual.md §6.1](manual.md) | [manual-local-control.md](../test/manual/manual-local-control.md) [button_test.c](../components/psmd_button/test/host/button_test.c) [mode_test.c](../components/psmd_mode/test/host/mode_test.c) | Confirmed |
| REQ-F-003 | `Output State` shall always be `OFF` at `Power-up`. | K1 | The output is `OFF` after every power-up. | specification.md §7 | [manual.md §4.2](manual.md) [manual.md §6.2](manual.md) | [manual-power-up.md](../test/manual/manual-power-up.md) [output_test.c](../components/psmd_output/test/host/output_test.c) | Confirmed |
| REQ-F-004 | `MU` shall measure continuously, independent of `Operation Mode`; `MC` shall read and report measured values only in `OPERATIONAL`. | K1 | Measured values continue to change in `LOCAL` and `PAIRING`, and no measured values are published there. | specification.md §8 | [manual.md §6.3](manual.md) | [manual-m5-measurement.md](../test/manual/manual-m5-measurement.md) | Confirmed |
| REQ-F-005 | `Operation Mode LED0`, `Operation Mode LED1` and `Output State LED` shall follow the specified patterns. | K1 | The two LEDs for `Operation Mode` follow specification.md §6 for `LOCAL`, `PAIRING`, `OPERATIONAL`, `IDENTIFY`, `OTA`, `OTA-MU`, `FEL` and `Power-up`; `Output State LED` follows `Output State`. | specification.md §6 | [manual.md §5.1](manual.md) [manual.md §6.1](manual.md) | [manual-local-control.md](../test/manual/manual-local-control.md) [mode_test.c](../components/psmd_mode/test/host/mode_test.c) [led_test.c](../components/psmd_led/test/host/led_test.c) | Confirmed |
| REQ-F-006 | `LOCAL` shall work without a cloud service or an internet connection, and without sending data outside the local network. | K1 | With the network disabled, `Short Press` still toggles `Output State`. | specification.md §2, §9 | [manual.md §2.1](manual.md) [manual.md §4.3](manual.md) | [manual-local-control.md](../test/manual/manual-local-control.md) | Confirmed |
| REQ-F-007 | Measured values shall be computed and reported also when no `Load` is connected. | K1 | Instantaneous values are reported as 0 with no load in `OPERATIONAL`; accumulated energy keeps its value. | specification.md §8 | [manual.md §6.3](manual.md) [manual.md §9](manual.md) | [manual-m5-measurement.md](../test/manual/manual-m5-measurement.md) | Confirmed |
| REQ-F-008 | Accumulated energy shall be owned by `MU` and continue independently of `Operation Mode`, `MC` power-up and `MU` power loss (`TBD-12`). | K1 | Energy grows while `MC` is in `LOCAL`/`PAIRING`, does not reset on an `MC` restart, and `MU` restores its last value after a power loss. | specification.md §8 | [manual.md §6.3](manual.md) | [manual-m6-energy.md](../test/manual/manual-m6-energy.md) | Confirmed |
| REQ-F-009 | PSMD shall accept and install a Matter OTA image from Home Assistant, and keep the previous firmware if the new image does not confirm its first boot (`TBD-41`). | K1 | Home Assistant offers an image with a higher version and the device reports the new version after the update; a power loss during download or before the first boot is confirmed leaves a working device. | specification.md §15 | [manual.md §7.1](manual.md) | [manual-m8-ota.md](../test/manual/manual-m8-ota.md) | Confirmed |
| REQ-N-001 | The firmware image shall fit the `ota_0` partition so that an OTA image can be written to the inactive slot. | K1 (`TBD-41`) | The build reports an image smaller than 0x1E0000 B; the image of 2026-12-10 was 1 870 992 B, 95 % of the slot. | specification.md §14 | [manual.md §7.1](manual.md) | [manual-nfr.md](../test/manual/manual-nfr.md) `NFR-01` | Confirmed 2026-12-10 |
| REQ-N-002 | Instantaneous measured values shall be reported once per `Measurement Interval` also when they are unchanged. | K4 (`TBD-C11`) | In `OPERATIONAL`, one `IM:ReportData` per 5 s sample for one minute; no gap longer than two intervals. | specification.md §8 | [manual.md §6.3](manual.md) | [manual-m5-measurement.md](../test/manual/manual-m5-measurement.md) `MV-04` | Confirmed 2026-11-28 |
| REQ-N-003 | Reporting shall resume within one `Measurement Interval` after the device returns to `OPERATIONAL`. | K4 (`TBD-C11`) | After the `Pairing Timeout` closes the window, the first sample and report arrive within 5 s (measured 3.0 s on 2026-12-09). | specification.md §4, §8 | [manual.md §6.1](manual.md) | [manual-m6-energy.md](../test/manual/manual-m6-energy.md) `EV-04` | Confirmed 2026-12-09 |
| REQ-N-004 | The firmware shall run in steady `OPERATIONAL` without restarting or losing reports. | K5 | After 60 min in `OPERATIONAL` with 5 s reports, Matter's `Uptime` keeps growing, `Reboot count` is unchanged and an `IM:ReportData` arrives every 5 s. | specification.md §14 | – | [manual-nfr.md](../test/manual/manual-nfr.md) `NFR-02` | Proposed |

Electrical safety, EMC, the environment and power consumption are not firmware
requirements: they are owned by [`hardware.md`](hardware.md) (`GAP-07`,
`TBD-13`–`TBD-15`, `TBD-23`, `TBD-25`–`TBD-27`).

### Test strategy

Tests are chosen by the lowest layer that can see the behavior:

| Layer | Covers | Runs |
|---|---|---|
| Host test | Policy and pure logic; IDF calls faked; `components/<module>/test/host/run.sh`. | Per commit, locally. |
| Unity on target | Drivers, pins and API calls; `test/`. | Before the manual plans. |
| Manual plan | Matter, Home Assistant, BLE, power loss, timing by eye; `test/manual/`. | Per increment. |

A requirement's `Test` cell names the plan that verifies it; a plan's `REQ`
column names the requirements each case verifies. A case is manual only when a
host test or the Unity app cannot see the behavior. `manual-m2-m3.md` is a
historical record, not current coverage. How a pass is recorded is in
[project.md](project.md) §4.

## 11. Data model

One measured value is one Matter attribute (`TBD-C12`). `MC` republishes the
`MU`'s sample and derives nothing (`TBD-C22`), so the sample is already in the
units Matter uses and `MC` does no scaling. The measured values are the fields
of `psmd_measurement_t` (`components/psmd_mu/include/psmd_measurement.h`);
`onoff` is the `OnOff` state, not a sample (`TBD-20`).

| Name | Type | Unit | Matter attribute | Reported | `Persisted State` |
|---|---|---|---|---|---|
| onoff | bool | – | `OnOff` (`0x0006`) | on change, from the button and from Home Assistant | yes, by Matter; forced `OFF` at `Power-up` (`REQ-F-003`) |
| vac | `int32` | mV | `Voltage` (`0x0090`) | every 5 s in `OPERATIONAL` | no |
| iac | `int32` | mA | `ActiveCurrent` | every 5 s in `OPERATIONAL` | no |
| papp | `int32` | mVA | `ApparentPower` | every 5 s in `OPERATIONAL` | no |
| pact | `int32` | mW | `ActivePower` | every 5 s in `OPERATIONAL` | no |
| preact | `int32` | mVAR | `ReactivePower` | every 5 s in `OPERATIONAL` | no |
| phase_delay | `int32` | percent100ths | `PowerFactor` | every 5 s in `OPERATIONAL` | no |
| frequency | `int32` | mHz | `Frequency` | every 5 s in `OPERATIONAL` | no |
| energy | `int64` | mWh | `CumulativeEnergyImported` (`EnergyMeasurementStruct.Energy`) | when it changes | yes, owned by `MU` (`TBD-12`) |

- **Interval.** All eight values come from one sample taken every 5 s
  (`TBD-C11`). The seven instantaneous ones are reported on every sample; the
  accumulated energy only when it changes (Matter 1.6.1 allows a
  non-meaningful delta to be omitted).
- **`timestamp`.** No value carries one. Matter's instantaneous attributes have
  none, and the optional `Start`/`End` fields of `EnergyMeasurementStruct` are
  omitted. `MC` has no time base of its own; a timestamp would have to come from
  the `MU` or from Matter (`TBD-28`).
- **Sign convention.** `MC` passes `preact` through unchanged, so the sign
  convention is part of the `MU` interface (`TBD-28`). `phase_delay` is
  `PowerFactor` in percent100ths, −10000…10000, and not an angle in degrees
  (`TBD-C19`).
- **Energy at `Power-up` and overflow.** `MU` owns the accumulated value and
  restores it after power loss, so `MC` never resets it (`TBD-12`) and nothing
  resets it from Home Assistant (`TBD-38`). The range is 0…2^62−1 mWh, the
  `Energy` constraint, which is also the `Accuracy` range; no wrap is handled
  because it is not reachable at mains loads (2^62 mWh ≈ 4.6×10^12 kWh).
- **Editable fields.** `onoff` is the only one, changed by the button and by
  Home Assistant.
- **Other persisted values.** The `SerialNumber`, the `Fabric`s, the Wi-Fi
  credentials and the settings are Matter's and are described in §12 and §14.
  `Operation Mode` is derived from the `Fabric` count at `Power-up` and is not
  persisted (§7).

## 12. Matter and Home Assistant

- `Commissioning` puts PSMD in a `Fabric` and makes the device controllable from
  Home Assistant.
- The commissioning QR is the Matter onboarding payload, built from
  `VendorID`/`ProductID`, the discriminator and passcode, and the BLE rendezvous
  flag (`TBD-24`).
- A shipped unit carries its own discriminator and passcode, provisioned at
  production, and a **label affixed to the device** with its QR code and manual
  pairing code. The firmware neither prints nor displays the code, and
  [`manual.md` §12.1](manual.md) only says where the label is.
- A commissioning window opens with `Long Press` into `PAIRING` and after the
  last `Fabric` is removed (`TBD-C21`); it lasts 3 min and the
  `Operation Mode LED1` slow-blinks while it is open (`TBD-33`). The window
  ESP-Matter opens at `Power-up` is closed again, so the device does not
  advertise for pairing then.
- A development build keeps CHIP's test payload, so all development boards share
  one code, and prints the QR and the manual pairing code to the serial log when
  a window opens. That log is how the manual test plans read the code; it is not
  the product behavior, and the dev board has no label.
- `Operation Mode` and transitions: §3–4. Measurement: §8.
- All eight measured values are exposed (`TBD-C23`).
- Home Assistant's Matter integration shows `ActivePower` as a primary sensor
  and `Voltage`, `ActiveCurrent`, `ApparentPower`, `ReactivePower`, `Frequency`
  and `PowerFactor` as diagnostic entities; energy is primary. This grouping is
  Home Assistant's and does not change the values (`TBD-C25`).
- `MC` uses the standard attributes in Electrical Power/Energy Measurement;
  Home Assistant's standard mapping is used. Correlation between values from
  the same sample happens at application level, not through a struct
  (`TBD-C12`).
- The mandatory Basic Information attributes carry development values until the
  product has its own (`TBD-30`): `VendorName` is `Consius AB` and `ProductName` is `PSMD`,
  `VendorID` is `0xFFF1` and `ProductID` `0x8000` (the CSA test IDs, which the
  test attestation carries), `HardwareVersion` 1/`1.0`, `SoftwareVersion`
  1/`0.1.0` and `SerialNumber` `PSMD-DEV`; `NodeLabel` and `Location` keep their
  defaults. They are set in `CMakeLists.txt` and `sdkconfig.defaults`, and read
  through CHIP's device instance info provider.
- `OnOff` (`0x0006`) mirrors `Output State` in both directions: a write from
  Home Assistant sets the `Output`, and a `Short Press` reports the new state.
  Its `StartUpOnOff` is `Off`, which matches `Power-loss Recovery` (§7).
- `Operation Mode`, its transitions and the button are §3–5; the LEDs are §6.
  `PAIRING` is entered with `Long Press`; the `Pairing Timeout` is open
  (`TBD-31`).
- `Pairing`/`Commissioning` Timeout, `Decommissioning`, `Factory Reset`,
  Wi-Fi provisioning, behavior when Home Assistant is unreachable, `Reconnect`,
  handling of multiple `Fabric` and the Home Assistant / `Matterjs Server`
  version are handled by ESP-Matter according to the Matter specification
  (`TBD-C13`).

### 12.1 Device types

PSMD is exposed as two device types on the same endpoint (`TBD-C9`):

| Device type | ID | Class | Role |
|---|---|---|---|
| **On/Off Plug-in Unit** | `0x010A` | Simple | Switches the `Output`. |
| **Electrical Sensor** | `0x0510` | Utility | Measures the connected `Load`. |

Core §9.2 allows several device types in `DeviceTypeList` on the same endpoint.
A cluster that is common to several device types on the endpoint shall exist as
one shared instance.

PSMD is implemented as a **plug-in unit** (On/Off Plug-in Unit, `0x010A`);
Mounted On/Off Control (`0x010F`) is not used (`TBD-C14`).

### 12.2 Clusters

| Cluster | ID | Required by | Conformance | Use |
|---|---|---|---|---|
| Identify | `0x0003` | On/Off Plug-in Unit | M | Identification during `Commissioning`. |
| Groups | `0x0004` | On/Off Plug-in Unit | M | Group control. |
| On/Off | `0x0006` | On/Off Plug-in Unit | M | `OnOff` mirrors `Output State`. |
| Level Control | `0x0008` | On/Off Plug-in Unit | O | Recommended for group control; must not affect `Output` beyond on/off. |
| Scenes Management | `0x0062` | On/Off Plug-in Unit | M | Scenes in Home Assistant. |
| Occupancy Sensing | `0x0406` | On/Off Plug-in Unit | O (client) | Not used by PSMD. |
| Electrical Power Measurement | `0x0090` | Electrical Sensor | O.a+ | Instantaneous measured values. |
| Electrical Energy Measurement | `0x0091` | Electrical Sensor | O.a+ | Energy measurement. |
| Power Topology | `0x009C` | Electrical Sensor | M | States which endpoints the measurement concerns (Core §11.8). |

The Electrical Sensor requires at least one of Electrical Power Measurement and
Electrical Energy Measurement (`O.a+`); PSMD uses both. Power Topology requires
exactly one of its three topology features; PSMD uses `TreeTopology`, because
the endpoint measures the load connected to itself (Core §11.8). The
`AvailableEndpoints` and `ActiveEndpoints` attributes belong to the other
features and are not used.

### 12.3 Endpoint and attributes

The node is endpoint 0; PSMD's two device types share **endpoint 1**.

| Cluster | Attribute | Type | PSMD |
|---|---|---|---|
| Identify `0x0003` | `Identify`, `IdentifyType` | – | Accepted and logged; no visible reaction yet (`TBD-37`). |
| On/Off `0x0006` | `OnOff` | bool | Mirrors `Output State` in both directions; reported on change. |
| On/Off `0x0006` | `StartUpOnOff` | enum | `Off` (`0`), which matches `Power-loss Recovery` (§7). |
| Electrical Power Measurement `0x0090` | `PowerMode` | enum | `AC` (`2`). |
| Electrical Power Measurement `0x0090` | `NumberOfMeasurementTypes` | uint8 | 7. |
| Electrical Power Measurement `0x0090` | `Voltage`, `ActiveCurrent`, `ActivePower`, `ApparentPower`, `ReactivePower`, `PowerFactor`, `Frequency` | nullable `int64` | One attribute per instant value, units in §11; `null` (unknown) until the first sample. `ActivePower` comes with the cluster, the other six are added. |
| Electrical Power Measurement `0x0090` | `Accuracy` | `MeasurementAccuracyStruct` | One entry: `ActivePower`, range 0…200 000 mW, max ±5 %. Placeholder until the `MU` calibration (`TBD-28`, `GAP-02`). |
| Electrical Power Measurement `0x0090` | `ReactiveCurrent`, `ApparentCurrent`, `RMSVoltage`, `RMSCurrent`, `RMSPower`, `NeutralCurrent`, `HarmonicCurrents`, `HarmonicPhases`, `Ranges` | – | Not exposed. |
| Electrical Energy Measurement `0x0091` | `CumulativeEnergyImported` | `EnergyMeasurementStruct` | `Energy` in mWh, accumulated by the `MU`; the optional `Start`/`End` timestamp and systime fields are omitted (§11). |
| Electrical Energy Measurement `0x0091` | `Accuracy` | `MeasurementAccuracyStruct` | One entry: `MeasurementType = ElectricalEnergy`, range 0…2^62−1 mWh. Placeholder as above. |
| Electrical Energy Measurement `0x0091` | `CumulativeEnergyReset` | – | Absent: nothing resets the total (`TBD-38`). |
| Power Topology `0x009C` | `FeatureMap` | – | `TreeTopology` only; no `AvailableEndpoints`/`ActiveEndpoints`. |
| Groups `0x0004`, Level Control `0x0008`, Scenes Management `0x0062` | – | – | Created by the On/Off Plug-in Unit device type; not used by PSMD beyond on/off. |

Reporting:

- In `OPERATIONAL` the seven instantaneous attributes are marked dirty on every
  5 s sample and reported whether or not the value changed; nothing is published
  in `LOCAL` or `PAIRING`.
- `CumulativeEnergyImported` is reported when it changes. Home Assistant also
  accepts a report of an unchanged value, but Matter 1.6.1 lets the server omit
  a non-meaningful delta, and the current stack does (`TBD-46`).
- With `Output State = OFF` the seven instantaneous values are 0 and the energy
  keeps its value (`TBD-C2`, `TBD-C16`).
- The report cadence and the retry after a `PAIRING` timeout are requirements in
  §10 (`REQ-N-002`, `REQ-N-003`).

## 13. Network and provisioning

The requirements [`manual.md`](manual.md) states in §2.3 and §2.1 have an
equivalent here:

- PSMD joins a **2.4 GHz** Wi-Fi network. The band follows the radio in the
  hardware, which is still open (`GAP-07`).
- The Home Assistant instance that administers PSMD is on the **same network**
  as PSMD: `Commissioning` uses BLE for the first `Fabric`, and the controller
  reaches the device over IP afterwards.
- The controller is Home Assistant with its Matter integration and a
  `Matterjs Server`: the image `ghcr.io/matter-js/matterjs-server`, run as the
  compose service `matter-server`. The firmware is verified against, and
  requires at least, Home Assistant 2026.12.0 with `Matterjs Server` 1.5.2
  (`TBD-29`, `TBD-47`).
- `LOCAL` needs no additional software and no internet connection: it works
  with the network down (`REQ-F-006`, [`manual.md`](manual.md) §2.1).

Wi-Fi provisioning, reconnection and behavior when Home Assistant is
unreachable are handled by ESP-Matter according to the Matter specification
(`TBD-C13`). The regulatory country code is set by the `Commissioner`
(`SetRegulatoryConfig` during `Commissioning`) and also limits the Wi-Fi
channels, so it is configured on the controller and never in PSMD (`TBD-C24`).

## 14. Build environment and runtime

- The software is built with **ESP-IDF 6.1** (`TBD-C8`) and **ESP-Matter**
  1.6.1 for Matter 1.6.1, taken as the component `espressif/esp_matter` from the
  ESP Component Registry. The ESP-IDF project is the repository root
  (`CMakeLists.txt`, `main/`, `components/`) and is built and flashed through
  the `esp-idf` MCP.
- Build, flash and debug steps, logging conventions and the ESP-IDF project
  standard are in [`../README.md`](../README.md); where the Espressif
  documentation lives is in [`lookup/esp-idf.md`](lookup/esp-idf.md).
- The development and verification target is an ESP32-C6 dev board
  (`TBD-C17`). It is chosen only to verify the build and flash environment: it
  says nothing about the product's electrical design, pin map or enclosure. The
  product's own board follows the hardware (`GAP-07`).
- The board is chosen at build time with `CONFIG_PSMD_BOARD` (the Kconfig lives
  in `components/psmd_board/`). The development board variant
  (`CONFIG_PSMD_BOARD_DEV`, default) is the ESP32-C6 with the button on GPIO3,
  active low; the `Operation Mode LED1` on GPIO2, active high; and `Output State`
  on GPIO1, active high, standing in for the relay (`TBD-C20`). The `Output
  State LED` is on the `Output State` line and has no pin of its own. `Operation Mode LED0`
  has no pin yet (`GAP-02`, `TBD-43`). The production board variant
  (`CONFIG_PSMD_BOARD_PRODUCTION`) has no pin map yet (`GAP-02`): selecting it
  stops the build with a message, so no pin is invented. Each board's pins and
  active levels are in `components/psmd_board/include/psmd_board.h`.
- The tests are a separate ESP-IDF project in [`../test/`](../test) (Unity),
  built and flashed the same way as the application. The manual test plans are
  in [`../test/manual/`](../test/manual/).
- `PU` and `MU` sit behind interfaces with a simulated backend, so the firmware
  runs without the real hardware (`TBD-C18`).
- `MU` is reached through `psmd_mu`, with two build-time backends:
  `CONFIG_PSMD_MU_SIM` (default on the development board) and
  `CONFIG_PSMD_MU_I2C` (the real interface, `TBD-28`; selecting it stops the
  build until the protocol exists). The simulated `MU` measures on its own 5 s
  cycle and does not follow `Operation Mode`; it models a fixed load while
  `Output State` is `ON`, and 0 instantaneous values while it is `OFF`. Its
  accumulated energy is kept across a power cycle (`TBD-12`): the simulated
  `MU` restores it from NVS, the real `MU` owns it across power loss; `MU`
  owns it across `MC` power-up either way. `MC` reads it only in `OPERATIONAL`.
- The Matter component recommends ESP-IDF v6.0.2; 6.1 is built and fits the
  partition, so the deviation is kept (`TBD-21`).
- Firmware and application versions are stored according to the data model
  above.

## 15. Security and updates

Matter attestation, key management and secure storage are not investigated yet;
authentication of a production image is open (`TBD-44`).

Firmware update is Matter OTA (`TBD-41`): the OTA Software Update Requestor
cluster (`0x002A`) on the root endpoint, enabled with
`CONFIG_ENABLE_OTA_REQUESTOR=y` in `sdkconfig.defaults`. PSMD implements only the
requestor; the provider is the Matter controller. Home Assistant's
`Matterjs Server` serves a Matter OTA image over BDX: with `enable_test_net_dcl` from
`/config/updates`, for a certified product from the DCL. The update is started
from Home Assistant; PSMD has no button or gesture for it. The image is
`build/psmd.bin` wrapped by `ota_image_tool.py` with the vendor and product IDs,
a higher numeric `SoftwareVersion` and a SHA-256 digest. ESP-Matter decodes the
Matter header and writes the inactive `ota_0`/`ota_1` slot, and `esp_ota_end`
validates the ESP-IDF app image (checksum and chip ID); the Matter digest is not
verified on the device, only by the provider that serves the image.

The image is confirmed with `esp_ota_mark_app_valid_cancel_rollback()` at the
end of the boot sequence (board, Matter, mode, measurement and button started),
with `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`. A crash or power loss before the
confirmation rolls back to the previous slot; a power loss during download
leaves the running app untouched, and the OTA data partition is written in two
sectors. The image is applied with the default 5 s delay before restart
(`CONFIG_OTA_AUTO_REBOOT_ON_APPLY`). `esp_matter_ota_requestor_set_config()` sets
the requestor watchdog to 300 s, so a provider that disappears mid-transfer is
declared failed instead of staying in progress for the 6 h default.

The 4 MB partition table keeps its two 1.875 MB slots. With the requestor and
rollback enabled the image is 1,870,992 B of 1,966,080 B, 95,088 B (4.8 %) free
(measured 2026-12-04, `TBD-41`); a change that grows the image beyond that needs
an 8 MB flash decision. The `Operation Mode LED1` fast-blinks while an
update is downloaded or applied and for 10 s after a failure; `Operation Mode LED0`, the other
half of the pattern, is not implemented yet (`GAP-02`).

Updating the `MU` by transferring an image from Home Assistant with Matter BDX
is a separate new feature (`TBD-42`); neither the protocol on the Home Assistant
side nor the transfer to the `MU` is specified.
