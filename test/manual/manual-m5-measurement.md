# Manual test plan – measurement in Matter and Home Assistant

**Power Switch and Measurement Device (PSMD)**

> Related: [`../../docs/project.md`](../../docs/project.md), [`../../docs/specification.md`](../../docs/specification.md),
> [`../../docs/questions.md`](../../docs/questions.md), [`../../docs/decisions/README.md`](../../docs/decisions/README.md), [`../../docs/manual.md`](../../docs/manual.md),
> [`README.md`](README.md)

> **Owner:** the manual tests that verify that the simulated `MU` reaches Home
> Assistant through the Electrical Sensor (M5).
> **Read when needed:** before and while testing a build on the development
> board, and when recording the result.

## 1. Scope

Covers [`../../docs/specification.md`](../../docs/specification.md) §8 and §11–12
for the instantaneous values of M5:

- The Electrical Sensor (`0x0510`) on the same endpoint as the On/Off Plug-in
  Unit, with Electrical Power Measurement (`0x0090`) and Power Topology
  (`0x009C`).
- The seven instantaneous values: voltage, current, active power, apparent
  power, reactive power, power factor and frequency.
- The values follow the simulator: a fixed load when `Output State = ON`, zeros
  when it is `OFF`.
- A report every 5 s in `OPERATIONAL`; nothing in `LOCAL` or `PAIRING`.

Not covered: energy (`CumulativeEnergyImported`, M6), `TBD-12`, reset from Home
Assistant (`TBD-38`), pairing itself (see [`manual-matter.md`](manual-matter.md)),
and the real `MU` (`TBD-28`, M7).

## 2. Preconditions

Everything is in [`README.md`](README.md) *Common preconditions*, plus:

| Item | Value |
|---|---|
| Firmware | The M5 build of this repository, built and flashed via the `esp-idf` MCP. |
| Flash | Erased, so the device has no `Fabric` and no Wi-Fi credentials at the start of `MV-01`. |
| Home Assistant | The previous PSMD node removed from the `Matter Server` (port 5580) before pairing, so the add-device flow does not stop on the old node (`TBD-32`). |
| Serial monitor | Open with timestamps visible: the 5 s cadence in `MV-04` is read from `I (<ms>)`. |

## 3. Expected simulated values

`Output State = ON` gives a fixed 180 W load; `Output State = OFF` is the
simulated no-load case (`TBD-C16`). The values are the same in every measurement
cycle.

| Value | Matter attribute | ON | OFF |
|---|---|---|---|
| Voltage | `Voltage` (mV) | 230 000 | 0 |
| Current | `ActiveCurrent` (mA) | 870 | 0 |
| Active power | `ActivePower` (mW) | 180 000 | 0 |
| Apparent power | `ApparentPower` (mVA) | 200 000 | 0 |
| Reactive power | `ReactivePower` (mVAR) | 87 178 | 0 |
| Power factor | `PowerFactor` (percent100ths) | 9 000 (0.90) | 0 |
| Frequency | `Frequency` (mHz) | 50 000 | 0 |

Home Assistant converts the Matter units to V, A, W, VA, var and Hz, so the
entity shows 230 V, 0.87 A, 180 W, 200 VA, 87.15 var, 0.90 and 50 Hz.

## 4. Test cases

| ID | Purpose | Steps | Expected result | REQ |
|---|---|---|---|---|
| **MV-01** | `Commissioning` and the new device type | On the erased board, hold the button into `PAIRING` (`LC-05`). In the Home Assistant Companion app, add the device with Matter and the code from the log. Open the device's page. | Log: `Electrical Sensor on endpoint 1: 7 instantaneous values reported every 5 s`, then `Commissioning complete` and `Operation Mode = OPERATIONAL`. The device page shows the switch and seven measurement entities (voltage, current, active power, apparent power, reactive power, power factor, frequency); none is permanently `unavailable`. | `REQ-F-004` |
| **MV-02** | No load: instantaneous values are 0 | With the device paired and `Output State = OFF`, wait at least 10 s. | Log line every 5 s: `V=0 mV I=0 mA S=0 mVA P=0 mW Q=0 mVAR phase=0 F=0 mHz`; the seven entities show 0. | `REQ-F-004`, `REQ-F-007` |
| **MV-03** | Load: the values follow the simulator | Switch the entity on and wait at least 10 s. | Log line every 5 s: `V=230000 mV I=870 mA S=200000 mVA P=180000 mW Q=87178 mVAR phase=9000 F=50000 mHz`; the entities show 230 V, 0.87 A, 180 W, 200 VA, 87.15 var, 0.90 and 50 Hz. Switch it off again: the values return to 0 within 5 s. | `REQ-F-004` |
| **MV-04** | A report every 5 s, also when nothing changed | With a steady load, read the monitor for 30 s without touching anything. | One `psmd_measure:` line every 5 s (the `I (<ms>)` timestamps are about 5000 apart) and one `IM:ReportData` to the `Matter Server` every 5 s, also while the value is unchanged. Home Assistant's `last_reported` does not move for an unchanged value in the current stack (`TBD-46`), and `last_updated` stands still because the value does not change; the log is the evidence for the cadence. | `REQ-F-004` |
| **MV-05** | No values in `PAIRING` | Hold the button into `PAIRING` (`LC-06`). Watch the log and Home Assistant for 30 s. Then let the window time out (3 min, `MT-09`). | `Operation Mode = PAIRING`: the `psmd_measure:` lines stop and no value changes in Home Assistant. After the window closes, `Operation Mode = OPERATIONAL` and the lines resume within 5 s. | `REQ-F-004` |
| **MV-06** | The Electrical Sensor is on the same endpoint | Open the `Matter Server` node view (port 5580) and expand endpoint 1. | The endpoint lists both device types and these clusters: `0x0090` Electrical Power Measurement with `PowerMode = 2` (AC) and `NumberOfMeasurementTypes = 7`, and `0x009C` Power Topology with feature map `0x0002` (`TreeTopology`) and no `AvailableEndpoints`/`ActiveEndpoints`. If the node view does not show clusters, record that and check the boot log only; nothing else in the plan depends on this case. | |
| **MV-07** | Values after a restart | With the device paired and the entity on, power-cycle the board. | After reconnect (`MT-10`) the `psmd_measure:` lines resume and the entities show the load again within 60 s; `Output State = OFF` after `Power-up` (`PU-03`), so the instantaneous values are 0 until the output is switched on again. | `REQ-F-004` |

## 5. Known pitfalls

- Home Assistant's `last_updated` follows the *state*, not the report, and in
  the current stack `last_reported` does not move for an unchanged value either
  (`TBD-46`). A fixed simulated load never changes the state, so use the log –
  the `psmd_measure:` lines and `IM:ReportData` – to see the 5 s cadence.
  `MV-04` fails only if the log stops.
- Home Assistant lists `ActivePower` under **Sensors** and voltage, current,
  apparent and reactive power, power factor and frequency under **Diagnostics**
  on the device page. That is Home Assistant's own classification of the Matter
  attributes (`TBD-C25`), not a PSMD deviation, and the entities work the same
  in automations and history.
- The entities may show `Unknown` until the first report after `Commissioning`;
  that is one 5 s cycle.
- A device that still has a `Fabric` opens no commissioning window at
  `Power-up`, so `MV-01` needs the erased flash.
- Home Assistant can keep the previous PSMD node after an erase. Remove it in
  the `Matter Server` web UI before pairing, as in [`manual-matter.md`](manual-matter.md).
- `PAIRING` lasts 3 min. Do not use `Long Press` to leave it: that
  decommissions the device (`MT-05`).
- The instantaneous values are recomputed every cycle; accumulated energy is
  owned by `MU`, kept across `Operation Mode`, `MC` power-up and power loss
  (`REQ-F-008`, `TBD-12`, M6; see [`manual-m6-energy.md`](manual-m6-energy.md)).
  `Output State = OFF` at `Power-up`, so instantaneous values are 0 until the
  output is on again.
