# Project plan – PSMD

**Power Switch and Measurement Device (PSMD)**

> Related: [`manual.md`](manual.md), [`specification.md`](specification.md),
> [`questions.md`](questions.md), [`decisions/`](decisions/README.md),
> [`glossary.md`](glossary.md)

> **Owner:** what is done when – phases, order, dependencies and exit criteria.
> **Read when needed:** [`questions.md`](questions.md) for the open questions and
> gaps (`TBD-NN`, `GAP-NN`), [`decisions/`](decisions/README.md) for the decided
> ones, [`README.md`](README.md) for the document map.

There are no dates. The plan gives the order, what each phase needs before it
starts and what it must produce before the next one starts.

## 1. How work flows

The flow end to end, with the reasons, is in [`flow.md`](flow.md); this section
is the normative order.

[`manual.md`](manual.md) owns the behavior; the specification and the glossary
are derived from it. A function that is added or removed starts in the manual,
and the same change updates the documents it reaches:

1. Change [`manual.md`](manual.md) first: what the user sees and does.
2. If a value is unknown, leave the placeholder and add or update the entry in
   [`questions.md`](questions.md). Do not guess.
3. Derive the change in [`specification.md`](specification.md) §3–10 and fill in
   the `Manual` column, and in [`glossary.md`](glossary.md) when a term is
   involved.
4. Update requirements and acceptance criteria in `specification.md` §10 when
   the behavior changed.
5. If the manual states something the specification cannot hold yet, record a
   gap. It is filled in later, not invented now.

The manual is not finished: functions can still be added and removed. Until it
is, the specification is derived from what the manual states today, and every
change to the manual is a change to the specification.

## 2. Status

Status is derived, not stored: open items are in [`questions.md`](questions.md),
decided ones in [`decisions/`](decisions/README.md), and each increment carries
its own state and date in the increment table below.

## 3. Phases

| # | Phase | Goal | Exit criteria | Depends on |
|---|---|---|---|---|
| 1 | Steering | The manual owns the behavior and the other documents derive from it. | No document contradicts the order in §1; `scripts/check_docs.py` passes. | – (done 2026-11-16) |
| 2 | Manual v1 | The manual covers the first version of the product. | The local UI is clarified. Done 2026-12-10: the UI section is removed, and `manual.md` §4.3 and §5.1 give the button, the LEDs and Home Assistant as the whole interface. | – (done 2026-12-10) |
| 3 | Specification detail | The specification is implementable. | The network requirements in `manual.md` §2.3 have an equivalent in `specification.md` §13 (done 2026-12-10). Endpoints, clusters, attributes, units, reporting and the data model per field are in `specification.md` §11–12 (done 2026-12-10). | 1, and the manual sections involved |
| 4 | Hardware interface | The interface between hardware and software is fixed. | `GAP-02` closed: the MU I2C interface (`TBD-28`), pin map for the button, the LEDs and the `Output`, active level, debounce and calibration. `GAP-07` closed: connectors, ratings, environment and technical data. | MU interface specification, hardware from K4 |
| 5 | Verification | Every requirement has an acceptance test. | Done 2026-12-10: every requirement in `specification.md` §10 names a test plan or case, including the four non-functional ones; `NFR-01` passed 2026-12-10 (1 870 992 B, 95 % of `ota_0`) and `NFR-02` is written but not run. | 3 |
| 6 | Firmware, simulated | PSMD behaves as specified on an ESP32-C6 dev board, with a simulated `PU` and `MU`. | M0–M6 are done: it builds and flashes, is commissioned in Home Assistant, the behavior in `manual.md` §4–§6 is reproducible on the dev board, and the simulated measurement is visible in Home Assistant. | M0–M2: none. The rest: the part of the specification detail and verification that the increment touches. |
| 7 | Real hardware | The simulated `PU` and `MU` are replaced by the real ones without changing application logic. | M7 is done: the same behavior and the same acceptance tests, with only the `mu_i2c` backend and the pin map changed. | 4, 6 |

Phase 6 is where the firmware work starts. Phases 2–5 continue in parallel and
are closed per increment: an increment that touches the Matter interface updates
the part of `specification.md` §12 it uses, an increment that measures updates
§11, and so on. `GAP-07` and the electrical limits do not block
phase 6, because the dev board and the simulation have no mains side.

## 4. Firmware increments

This is the order inside phase 6, except `M8`: it depends on M6, not on M7, and
may be taken before M7. Every increment ends with something observable on the
dev board or in Home Assistant, and leaves the documents it touches updated.

`planned`: not started. `implemented`: the code is in place but not all tests in
its exit criteria have run. `verified`: every requirement it covers has a passing
case with a run date. A host test alone does not make an increment `verified`
when the behavior needs Home Assistant.

| # | Increment | What | Exit criteria |
|---|---|---|---|
| **M0** (done 2026-11-19) | Environment | ESP-IDF 6.1 with target `esp32c6`; ESP-Matter 1.6.1 as the component `espressif/esp_matter` from the ESP Component Registry; `TBD-21` settled. | The `psmd` project builds via the `esp-idf` MCP. |
| **M1** (done 2026-11-19) | Matter on/off | ESP-IDF project at the repository root: one endpoint, On/Off Plug-in Unit (`0x010A`), `OnOff`, `Output State` on a GPIO. No PSMD logic yet. | Builds and flashes; the device boots and opens the commissioning window. |
| **M2** (done 2026-11-26) | Pairing with Home Assistant | `Commissioning` over BLE into the `Matterjs Server` on the test network (`TBD-29`). | Home Assistant switches `Output State`; the device reconnects after a reboot; decommissioning works. |
| **M3** (verified 2026-11-26) | Development board and local control | Board variants (`CONFIG_PSMD_BOARD`): the development board (`CONFIG_PSMD_BOARD_DEV`) has the button on GPIO3 (active low), the `Operation Mode LED1` on GPIO2 (active high), and `Output State` on GPIO1 (active high) with the `Output State LED` on the same line; the production board is a placeholder whose pin map is open. Matter's device identity and mandatory attribute values (`TBD-30`), `Operation Mode`, transitions, button, LEDs and `Power-up`. No measurement in this increment (`M4`–`M6`). | Home Assistant shows PSMD's vendor, product and version attributes, and `Output State` follows the button and Home Assistant; the `Operation Mode LED1` patterns and the 3 s `Press Threshold` in `manual.md` §6.1 are reproducible on the dev board (the dev board has no `Operation Mode LED0`, `GAP-02`); `Output State = OFF` at `Power-up`. Decommissioning works as in [`../test/manual/manual-matter.md`](../test/manual/manual-matter.md), and the boot, button and LED behavior as in [`../test/manual/manual-power-up.md`](../test/manual/manual-power-up.md) and [`../test/manual/manual-local-control.md`](../test/manual/manual-local-control.md). Run 2026-11-26: 21 pass, 5 not run (`LC-04`, `LC-07`, `LC-08`, `MT-06`, `MT-07`); the vendor name needs a re-interview (`TBD-30`) and Identify has no visible reaction yet (`TBD-37`). See [`../test/manual/README.md`](../test/manual/README.md). |
| **M4** (implemented, verified 2026-11-27) | Simulated `MU` | One interface for the `MU` (`psmd_mu_init`, `psmd_mu_read`) and a simulated backend (`CONFIG_PSMD_MU_SIM`). The simulated `MU` measures on its own 5 s cycle, independent of `Operation Mode`: a fixed load when `Output State` is `ON`, 0 instantaneous values when it is `OFF` (the simulated no-load case), and accumulated energy that also grows in `LOCAL`/`PAIRING`. `MC` reads and logs only in `OPERATIONAL`. | The simulated values appear in the log in `OPERATIONAL`; energy keeps growing across `LOCAL`/`PAIRING`; a host test covers the values and energy accumulation. |
| **M5** (implemented, verified 2026-11-28) | Measurement in Matter | Electrical Sensor endpoint, Electrical Power Measurement (all seven instantaneous values, `TBD-C23`) and Power Topology. | Home Assistant shows the values, they follow the simulator and are reported every 5 s. |
| **M6** (implemented, verified 2026-12-09) | Energy | Electrical Energy Measurement `0x0091`, `CumulativeEnergyImported` (`EnergyMeasurementStruct`, mWh; IMPE+CUME), `Accuracy` placeholder; `TBD-12`: `MU` keeps the accumulated value across power loss (simulated `MU` in NVS); reset from Home Assistant is deferred (`TBD-38`). | Home Assistant shows the energy increasing, and the behavior across `Power-up` follows `TBD-12`. Reset from Home Assistant is not part of this increment (`TBD-38`). Plan: [`../test/manual/manual-m6-energy.md`](../test/manual/manual-m6-energy.md). |
| **M7** | Real hardware | The `mu_i2c` backend against the MU interface (`TBD-28`), the pin map and the calibration (`GAP-02`), and the real `PU` replace the simulation. | The same tests pass on the real device; only the backend and the pin map changed. |
| **M8** (done 2026-12-04: `OTA-03`, `OTA-06`, `OTA-08` and `OTA-09` passed) | OTA | Matter OTA Requestor (`TBD-41`): the root-endpoint cluster, rollback confirmation, one version source, the image build step and the Home Assistant path. It depends on M6, not M7. | The image with the requestor and rollback enabled still fits the slot; Home Assistant offers an OTA image built from `build/psmd.bin`, the device applies it, reports the new version and keeps its `Fabric`; a power cut during download leaves the old version running, and a confirmed image survives a power cycle. Version and vendor/product matching are the provider's, and rollback of an unconfirmed image is ESP-IDF's; neither is retested. Plan: [`../test/manual/manual-m8-ota.md`](../test/manual/manual-m8-ota.md). |

The simulator is not deleted in M7: it stays as a backend for tests.

OTA firmware update is `M8` (`TBD-41`). It depends on M6, not on M7, and can be
taken before M7 on the development board.
Updating the `MU` with an image transferred from Home Assistant over Matter BDX is
a separate new feature (`TBD-42`), also outside M0–M8.

**Remember to implement `TBD-43`:** the patterns for `Operation Mode LED0` and
`Operation Mode LED1` are decided in
[`TBD-43`](decisions/TBD-43-led0-and-led1-mode-patterns.md), but no
`Operation Mode LED0` function is implemented yet. When `Operation Mode LED0`'s
GPIO is assigned (`GAP-02`), add `Operation Mode LED0` to `psmd_board`/`psmd_led`
and show the decided patterns for `LOCAL`, `PAIRING`, `OPERATIONAL`, `IDENTIFY`,
`OTA`, `OTA-MU`, `FEL` and `Power-up`. Connect `IDENTIFY`, `OTA` and `OTA-MU`
when those features are built.

**M4 result (2026-11-27):** verified on the dev board. With `Output State = OFF`
the log showed 0 instantaneous values and 0 mWh. With it `ON`, the log showed
230 V, 870 mA, 200 VA, 180 W, 87.178 var, PowerFactor 0.90 and 50 Hz, and the
energy rose by 250 mWh per 5 s. Energy continued from 0 to 3500 mWh while
`Operation Mode` was `LOCAL`, `OPERATIONAL` and `PAIRING`; the measurement log
stopped in `PAIRING`. The test harness forced `OPERATIONAL` rather than reaching
it through commissioning.

**M5 result (2026-11-28):** verified on the dev board; all `MV-01`–`MV-07` in
[`../test/manual/manual-m5-measurement.md`](../test/manual/manual-m5-measurement.md)
passed. The Matter Server node view shows both device types on endpoint 1
(`0x010A` and `0x0510`) with `0x0090` (`ALTC`, `PowerMode = 2`,
`NumberOfMeasurementTypes = 7`, the seven attributes, `FeatureMap = 2`) and
`0x009C` (`TREE`, `FeatureMap = 2`, no `AvailableEndpoints`/`ActiveEndpoints`).
Home Assistant shows 230 V, 0.87 A, 180 W, 200 VA, 87.15 var, 0.90 and 50 Hz
with the load on and zeros with it off; `IM:ReportData` goes out every 5000 ms,
including while the value is unchanged. Both flows stop in `PAIRING` and resume
within 5 s after the 180 s timeout, and again after a restart. Two `Fabric`s
(Google `0x6006` and the HA `Matter Server` `0xFFF1`) came from the Android
flow, as in `MT-01`. The `Accuracy` entry is a placeholder until the MU
calibration (`TBD-28`); the simulated energy is in RAM and starts at 0 after a
restart (`TBD-12`, M6).

**M6 result (2026-12-09):** verified on the dev board; all `EV-01`–`EV-07` in
[`../test/manual/manual-m6-energy.md`](../test/manual/manual-m6-energy.md)
passed (flash not erased, so the run continued from a stored 16000 mWh). The
energy rose by 250 mWh per 5 s with `Output State = ON` and stood still with it
`OFF`; it kept counting through `PAIRING` and resumed reporting 3.0 s after the
180 s window, and it survived a power cycle from the stored value. Endpoint 1
reports `FeatureMap = 0x0005` and `Accuracy` with `MeasurementType =
ElectricalEnergy` on `0x0091`; `CumulativeEnergyReset` is absent, so nothing
resets the total (`TBD-38`). Home Assistant 2026.12.0 with `ghcr.io/matter-js/matterjs-server:1.5.2`
does not move `last_reported` for an unchanged Matter value, so the 5 s cadence
is read from the log (`TBD-46`).

## 5. Work items

The gap IDs (`GAP-NN`) are defined in [`questions.md`](questions.md); the phase
each one is closed in is given by its exit criterion in the phase table above.
Open questions (`TBD-NN`) are worked in the phase of the document they affect
and are defined in [`questions.md`](questions.md) too; they are not repeated
here.

`TBD-45` (factory firmware rollback) is not part of M1–M8; it must be decided
before the production release. The production release also requires no
placeholders in the shipped chapters of [`manual.md`](manual.md), a decision
on `TBD-44` (image authentication), and per-unit commissioning data with its
label (`TBD-48`).
