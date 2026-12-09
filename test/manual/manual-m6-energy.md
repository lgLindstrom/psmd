# Manual test plan – energy in Matter and Home Assistant

**Power Switch and Measurement Device (PSMD)**

> Related: [`../../docs/project.md`](../../docs/project.md), [`../../docs/specification.md`](../../docs/specification.md),
> [`../../docs/questions.md`](../../docs/questions.md), [`../../docs/decisions/README.md`](../../docs/decisions/README.md), [`../../docs/manual.md`](../../docs/manual.md),
> [`README.md`](README.md), [`manual-m5-measurement.md`](manual-m5-measurement.md)

> **Owner:** the manual tests that verify that accumulated energy from the `MU`
> reaches Home Assistant through Electrical Energy Measurement (M6).
> **Read when needed:** before and while testing a build on the development
> board, and when recording the result.

## 1. Scope

Covers [`../../docs/specification.md`](../../docs/specification.md) §8 and §11–12
for **Energy** (`CumulativeEnergyImported`, M6):

- Electrical Energy Measurement (`0x0091`) on the same endpoint as the On/Off
  Plug-in Unit and Electrical Power Measurement, features `IMPE` + `CUME`
  (`FeatureMap` `0x0005`), no `EXPE`/`PERE`, no `CumulativeEnergyReset`.
- `CumulativeEnergyImported` = `EnergyMeasurementStruct`, `Energy` in **mWh**,
  no `Start`/`End` timestamps; the mandatory `Accuracy` attribute present.
- Accumulated energy owned by the `MU`, never by `MC` (`TBD-C22`);
  `MC` republishes. Simulated `MU`: **+250 mWh per 5 s cycle while
  `Output State = ON`**, no growth while `OFF`; instantaneous values are not
  part of this plan (see `manual-m5-measurement.md`).
- Accumulated value kept across `Operation Mode`, `MC` power-up and power loss
  (`TBD-12`, `REQ-F-008`); simulated `MU` restores it from NVS.
- In `OPERATIONAL`, **nothing** is published in `LOCAL`/`PAIRING`, but
  counting continues there; `REQ-F-008`. Serial `psmd_measure` is every 5 s.
  The **seven instantaneous** values are reported every 5 s whether changed or
  not; **energy `CumulativeEnergyImported` is only reported when it changes**
  (no-load / `Output State = OFF` / unchanged → no report; Matter 1.6.1:
  min 1 s / max 60 s, may omit non-meaningful deltas).

Not covered: energy reset from Home Assistant (`TBD-38`, deferred, not in M6),
pairing itself (see [`manual-matter.md`](manual-matter.md)), the real `MU`
(`TBD-28`, `GAP-02`, M7), `Accuracy` calibration (`TBD-28`), the seven
instantaneous values (`manual-m5-measurement.md`).

## 2. Preconditions

Everything is in [`README.md`](README.md) *Common preconditions*, plus:

| Item | Value |
|---|---|
| Firmware | The M6 build of this repository, built and flashed via the `esp-idf` MCP. |
| Flash | Erased for `EV-01`, so the device has no `Fabric`, no Wi-Fi credentials and no stored energy; `EV-06` needs a stored value. |
| Home Assistant | The previous PSMD node removed from the `Matter Server` (port 5580) before pairing (`TBD-32`); see [`manual-matter.md`](manual-matter.md). |
| Serial monitor | Open with timestamps visible: the `E=… mWh` field in the 5 s `psmd_measure:` line. |

## 3. Expected simulated energy

`Output State = ON` gives a fixed 180 W load; 180 W × 5 s = **250 mWh per
cycle**. `Output State = OFF` is the simulated no-load case (`TBD-C16`): nothing
accumulates. Measurement runs also in `LOCAL`/`PAIRING`, but values are
published only in `OPERATIONAL`. `Output State = OFF` at `Power-up`
(`PU-03`, `TBD-C7`).

| Value | Matter attribute | ON | OFF |
|---|---|---|---|
| Energy | `CumulativeEnergyImported` (`EnergyMeasurementStruct.Energy`, mWh) | +250 mWh per 5 s | unchanged |

Home Assistant converts mWh to kWh on its energy entity; 250 mWh/5 s = 180 W.

## 4. Test cases

| ID | Purpose | Steps | Expected result | REQ |
|---|---|---|---|---|
| **EV-01** | Cluster and attributes | On the erased board, pair it (`LC-05`, `MT-01`). Open endpoint 1 in the `Matter Server` node view (port 5580). In Home Assistant, open the device page. | Endpoint lists `0x0091` Electrical Energy Measurement in addition to `0x0090`/`0x009C`; `FeatureMap = 0x0005` (`IMPE`+`CUME`); `CumulativeEnergyImported` present (null only until the first 5 s sample); mandatory `Accuracy` present with `MeasurementType = ElectricalEnergy`, one range; no `CumulativeEnergyReset`. Home Assistant shows an energy entity; none permanently `unavailable`. | `REQ-F-008` |
| **EV-02** | No load: energy does not grow | With the device paired and `Output State = OFF`, note the energy value, wait at least 15 s. | `psmd_measure:` `E=…` stays at the stored value; `P=0 mW`; the energy entity does not increase. | `REQ-F-007`, `REQ-F-008`, `TBD-C16` |
| **EV-03** | Load: energy grows by 250 mWh per 5 s | Switch the entity on, note the value, wait at least 15 s. | `E=… mWh` increases by 250 each 5 s in the log; `CumulativeEnergyImported.Energy` likewise; Home Assistant energy increases (total kWh rises). Switch it off again: `P=0 mW`, energy stops growing. | `REQ-F-008`, `TBD-C11` |
| **EV-04** | Counting in `LOCAL`/`PAIRING`, reporting only in `OPERATIONAL` | With the output on, note the energy value. Hold the button into `PAIRING` (`LC-06`) for at least 10 s, then let it time out (3 min, `MT-09`). While in `PAIRING`, switch nothing. | In `PAIRING`: no `psmd_measure:` lines, nothing new in Home Assistant, but energy keeps accumulating internally; after the window closes, `OPERATIONAL` resumes within 5 s and `CumulativeEnergyImported` shows the value including the `PAIRING` period. | `REQ-F-008`, `REQ-F-004`, `TBD-C1` |
| **EV-05** | 5 s serial + reporting cadence | With a steady load (or `OFF`), read the monitor for 30 s and watch `last_reported`. | One `psmd_measure:` line every 5 s. **Seven instantaneous (`0x0090`)** in `OPERATIONAL` every 5 s **whether or not changed**, visible as `IM:ReportData` in the log; HA `last_reported` does **not** move for an unchanged value in the current stack (`TBD-46`) and `last_updated` stands still, so the log is the evidence. **Energy `CumulativeEnergyImported` (`0x0091`)** is **not** guaranteed every 5 s when unchanged: it is reported **when it changes**; `Output State = OFF`/no-load/unchanged → nothing; `Output State = ON` (+250 mWh/5 s) → it updates. | `REQ-F-004` |
| **EV-06** | Energy survives power loss (`TBD-12`) | With the output on, note the energy value; power-cycle the board; wait for reconnect (`MT-10`) and at least one 5 s cycle. | Log `Restored accumulated energy … mWh` from `psmd_mu`; `CumulativeEnergyImported` continues from the stored value, not 0; no drop in Home Assistant. `Output State = OFF` after `Power-up`, so energy does not grow until switched on; `MC` restart alone never resets it; instantaneous values are 0 until the output is on again. | `REQ-F-008`, `TBD-12`, `TBD-C22`, `PU-03` |
| **EV-07** | No energy reset from Home Assistant (`TBD-38` deferred) | Inspect the energy entity in Home Assistant and the `Matter Server` node view. | No reset button/service for `CumulativeEnergyImported`, no writable attribute, no reset command; `CumulativeEnergyReset` absent. Nothing in M6 resets the accumulated energy (`TBD-38`). | |

## 5. Known pitfalls

- `CumulativeEnergyImported` is `EnergyMeasurementStruct`, **not** a bare
  integer, and `Energy` is in **mWh**; Home Assistant shows kWh. It is
  **cumulative**, not an instantaneous value (`specification.md` §8);
  instantaneous power is `ActivePower` on `0x0090`.
- Home Assistant's `last_updated` follows the *state*, not the report, and
  `last_reported` does not move for an unchanged value in the current stack
  (`TBD-46`). The 5 s-every-time guarantee applies to the **seven
  instantaneous** values, not `CumulativeEnergyImported`; use the log
  (`psmd_measure:` and `IM:ReportData`) as the evidence. **Energy with
  `Output State = OFF` produces no HA update.**
- `Output State = OFF` at `Power-up`, so after `EV-06` energy does not grow
  until the output is switched on again, although it is not lost.
- `Accuracy` is a **placeholder** until MU calibration (`TBD-28`, `GAP-02`);
  Home Assistant still shows energy; only accuracy metadata is provisional.
- `TBD-38` (reset from Home Assistant) is **not** part of M6; Matter 1.6.1 has
  no writable cumulative-energy attribute and no reset command.
- The simulated `MU` stores energy in NVS on the same flash as the device
  (committed each changed cycle); a corrupt/missing value starts from the last
  stored value or 0 and measurement is not blocked. Flash-wear throttling is a
  known `shortcut:` for the real `MU` (`TBD-28`, M7).
- On OTA restart, `OnOff` behavior differs from `Power-up`, but
  `Output State` is still `OFF` here; `TBD-12` energy is unaffected.
- `PAIRING` lasts 3 min; do not use `Long Press` to leave it (decommissions,
  `MT-05`); `PAIRING` at `Power-up` without a `Fabric`... `MT-10`.
- Erase flash for `EV-01`; remove any leftover PSMD node in `Matter Server`.
