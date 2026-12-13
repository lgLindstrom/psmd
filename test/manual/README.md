# Tests – PSMD

**Power Switch and Measurement Device (PSMD)**

> Related: [`../../docs/specification.md`](../../docs/specification.md),
> [`../../docs/project.md`](../../docs/project.md), [`../../docs/questions.md`](../../docs/questions.md), [`../../docs/decisions/README.md`](../../docs/decisions/README.md)

> **Owner:** the manual test plans that verify a build on the development board.
> **Read when needed:** before testing a build on the board, and when recording
> the result of an increment.

The tests here are manual unless a plan says otherwise. A case is manual only
when a host test or the Unity app cannot see the behavior; the layer rule is in
[`../../docs/specification.md`](../../docs/specification.md) §10. The
requirements and their acceptance criteria are in the same section; the
increments and their exit criteria are in
[`../../docs/project.md`](../../docs/project.md) §4.

## 1. Test plans

| Plan | Covers | Test cases | State |
|---|---|---|---|
| [`manual-power-up.md`](manual-power-up.md) | `Boot Mode`, the startup `Fast Blink`, `Output State = OFF` at `Power-up`, the `SerialNumber`, the onboarding code. | `PU-01`–`PU-05` | Run 2026-11-26, pass |
| [`manual-local-control.md`](manual-local-control.md) | Button, `Press Threshold`, debounce, `Operation Mode` transitions, `Operation Mode LED1`, `Output State` and its LED on GPIO1. | `LC-01`–`LC-10` | Run 2026-11-26; `LC-04`, `LC-07`, `LC-08` not run, their logic is asserted by the button host test |
| [`manual-matter.md`](manual-matter.md) | `Commissioning`, the identity Home Assistant shows, control from Home Assistant, reconnect, decommissioning, the `Matter Server` node, `Pairing Timeout`, removing the device while another administrator exists. | `MT-01`–`MT-11` | Run 2026-11-26; `MT-06`, `MT-07` not run |
| [`manual-m5-measurement.md`](manual-m5-measurement.md) | The Electrical Sensor, the seven instantaneous values in Home Assistant, the 5 s reporting and the values across `Operation Mode` and `Output State`. | `MV-01`–`MV-07` | Run 2026-11-28, pass |
| [`manual-m6-energy.md`](manual-m6-energy.md) | Electrical Energy Measurement, `CumulativeEnergyImported`, the energy in Home Assistant, across `Operation Mode` and power loss (`TBD-12`), and that energy reset is deferred (`TBD-38`). | `EV-01`–`EV-07` | Run 2026-12-09, pass |
| [`manual-m8-ota.md`](manual-m8-ota.md) | Matter OTA (`TBD-41`): the requestor, the update offer from Home Assistant, install, power loss, rollback, failure and the `Operation Mode LED1`. Version and vendor/product matching, and fabric access, are Matter's and are not retested (`OTA-04`/`OTA-05`/`OTA-10`); rollback is ESP-IDF's and is covered by `OTA-08` (`OTA-07`). | `OTA-01`–`OTA-03`, `OTA-06`, `OTA-08`, `OTA-09` | Run 2026-12-04; `OTA-03`, `OTA-06`, `OTA-08`, `OTA-09` pass |
| [`manual-nfr.md`](manual-nfr.md) | The non-functional requirements in `specification.md` §10 that need the board: the image fit in the `ota_0` slot and a steady hour in `OPERATIONAL`. | `NFR-01`, `NFR-02` | `NFR-01` pass 2026-12-10; `NFR-02` not run |
| [`manual-m2-m3.md`](manual-m2-m3.md) | Historical: M2 and M3 as they were written and run. | `TC-01`–`TC-15` | Kept as the M2/M3 record; superseded by the three plans above |

The LEDs are covered: `Operation Mode LED1` shows `Operation Mode`, and
`Output State LED` is on the `Output State` line and follows it (`LC-09`).
`Operation Mode LED0` is not on the development board (`GAP-02`). `manual-m5-measurement.md` covers the instantaneous
values; `manual-m6-energy.md` covers accumulated energy (M6).

The Unity test app in [`../`](../) (`test/`, an ESP-IDF project of its own) is a
bring-up check before the plans: `test/main/test_ui.c` blinks the `Operation Mode
LED` fast and `Output State` slow for 10 s. It asserts the driver calls; the
blink is checked by eye. The `Operation Mode` policy (`psmd_mode`) has no Unity
case on the target: the host tests cover it, and `LC-01`–`LC-10` are the on-board
integration check.

Pure logic is not in the plans: it is asserted by the host tests in
`components/<module>/test/host/`, run as described in
[`../../README.md`](../../README.md) §Tests. The button test covers the `Press
Threshold`, the debounce and one event per press, so `LC-04`, `LC-07` and `LC-08`
only confirm that the real button reaches that logic. The `psmd_mode` test
covers the transitions, the button policy per mode, the startup blink and the
OTA override; the `psmd_led` test covers the blink timing; and the `psmd_output`
test covers `Output State` on the pin, so `LC-01`–`LC-03`, `LC-05`, `LC-06`,
`LC-09` and `LC-10` confirm the pins and the timing on the board.

| Old case | Now |
|---|---|
| `TC-01` | `PU-01` |
| `TC-02` | `LC-01` |
| `TC-03` | `LC-03`, `LC-05` |
| `TC-04` | `MT-05` |
| `TC-05` | `MT-01` |
| `TC-06` | `MT-02` |
| `TC-07` | `MT-03` |
| `TC-08` | `LC-02` |
| `TC-09` | `PU-02`, `MT-10` |
| `TC-10` | `PU-03` |
| `TC-11` | `MT-06` |
| `TC-12` | `MT-07` |
| `TC-13` | `MT-09` |
| `TC-14` | `MT-04` |
| `TC-15` | `MT-08` |

## 2. Common preconditions

| Item | Value |
|---|---|
| Build | This repository, `CONFIG_PSMD_BOARD_DEV`, ESP-IDF 6.1, ESP-Matter 1.6.1. |
| Board | ESP32-C6 development board. |
| Button | GPIO3, active low, internal pull-up. |
| `Operation Mode LED1` | GPIO2, active high. |
| `Output State` | GPIO1, active high, standing in for the relay; the `Output State LED` is on the same line. |
| Output measurement | Multimeter or LED on GPIO1 and GND (optional but recommended). |
| Home Assistant | Matter integration with its `Matter Server`, same 2.4 GHz network, BLE adapter in range. |
| Serial monitor | Open on the board's USB port, 115200 baud. |

## 3. Log markers

Filter the serial log on `psmd_` and on `chip[SVR]`/`chip[DL]`. The relevant
lines:

| Marker | Meaning |
|---|---|
| `psmd_main: SerialNumber = PSMD-DEV-<MAC>` | The per-unit serial number was stored. It is printed only when it changed. |
| `psmd_main: Fabrics at Power-up = <n>` | How many `Fabric`s the device had at boot; 0 means it is commissionable. |
| `psmd_main:   index <i> compressed 0x… fabric 0x… node 0x… vendor 0x…` | One line per `Fabric`, logged at `Power-up`, when a window opens, after `Commissioning complete` and after a removal. The same `compressed` value twice means two entries of the same `Fabric`; two different values mean two controllers. |
| `psmd_mode: Operation Mode = <mode> at Power-up` | `Boot Mode` decided. |
| `psmd_mode: Operation Mode = <mode>` | A transition happened. |
| `psmd_button: Short Press` / `Long Press` | Debounced button event (3 s `Press Threshold`). |
| `psmd_output: Output State = ON/OFF` | `Output State` changed. |
| `psmd_main: Electrical Sensor on endpoint <n>: 7 instantaneous values reported every 5 s` | The Electrical Sensor (M5) was added to the endpoint; a boot without it is aborted before this line. |
| `psmd_measure: V=… mV I=… mA S=… mVA P=… mW Q=… mVAR phase=… F=… mHz E=… mWh` | One measurement sample read in `OPERATIONAL`, once per 5 s cycle. It stops in `LOCAL` and `PAIRING`. |
| `psmd_main: Commissioning window opened` | A commissioning window is open. |
| `psmd_main: Commissioning complete` | The device joined a `Fabric`. |
| `psmd_main: Commissioning window closed` | The window closed (timeout or abort). |
| `chip[SVR]: Fabric already commissioned. Disabling BLE advertisement` | The device booted with at least one `Fabric`, so BLE advertising is off. |
| `psmd_main: Fabric removed (<n> left)` | A `Fabric` was removed; `<n>` remain. Only 0 makes the device commissionable again. |
| `psmd_main: Wi-Fi credentials erased` | The last `Fabric` was removed, so the network configuration is gone too. |
| `psmd_main: Factory reset` | A `Long Press` in `PAIRING` erased the Fabric. |
| `psmd_main: OTA: <state>` | The requestor changed state: `download in progress`, `download complete`, `apply in progress`, `apply complete`, `download failed`, `download aborted` or `apply failed`. |
| `psmd_main: OTA image state: <state>` | The running slot's OTA state at boot: `PENDING_VERIFY` on the first boot of a new image, `VALID` after confirmation, `UNDEFINED` for a slot flashed with `esptool`. |
| `psmd_main: OTA image confirmed` | The new image called `esp_ota_mark_app_valid_cancel_rollback()`. |
| `chip[SVR]: SetupQRCode: [...]` and the manual code | The onboarding payload. |

## 4. Conventions

- A test case ID is `<plan prefix>-NN` and unique in the library: `PU` for
  `Power-up`, `LC` for local control, `MT` for Matter, `MV` for measured
  values, `EV` for energy, `OTA` for OTA and `NFR` for the non-functional
  requirements. `TC-NN` is used only by the
  historical plan, where it is unique within that plan.
- A case names the requirement it verifies when one exists
  ([`../../docs/specification.md`](../../docs/specification.md) §10).
- A plan records the firmware commit, the board's MAC and pass/fail per case.
- The result of an increment goes into [`../../docs/project.md`](../../docs/project.md) §4.
- A failure that needs a decision is recorded in
  [`../../docs/questions.md`](../../docs/questions.md); a missing requirement is a gap there.

## 5. Record the result

| Field | Value |
|---|---|
| Date | |
| Firmware | commit and build time |
| Board | MAC printed at boot |
| Plan | `PU`, `LC`, `MT`, `MV`, `EV` or `OTA`, and the cases run |
| Result | pass / fail / not run, with a note per failure |

### Run 2026-11-26

| Field | Value |
|---|---|
| Date | 2026-11-26 |
| Firmware | the commit of 2026-11-26, built via the `esp-idf` MCP; ESP-IDF 6.1, ESP-Matter 1.6.1, `esp32c6` |
| Board | ESP32-C6 development board, MAC `40:4C:CA:57:EC:7C` (`PSMD-DEV-404CCA57EC7C`) |
| Plan | `PU-01`–`PU-05`, `LC-01`–`LC-10`, `MT-01`–`MT-11` |
| Result | 21 pass, 5 not run; notes below |

| Case | Result | Note |
|---|---|---|
| `PU-01` | pass | `LOCAL`, fast blink 5 s, no QR or window, `Output State = OFF` |
| `PU-02` | pass | Boot with two `Fabric`s: `OPERATIONAL`, fast blink then on, no QR |
| `PU-03` | pass | Entity `ON` before the power cycle, `OFF` after |
| `PU-04` | pass | `SerialNumber` written once; not rewritten after the factory reset |
| `PU-05` | pass | Fast blink about 5 s in both boots |
| `LC-01` | pass | Short Press toggles `Output State`, mode unchanged |
| `LC-02` | pass | Short Press in `OPERATIONAL` toggles and Home Assistant follows |
| `LC-03` | pass | Short Press in `PAIRING` toggles nothing |
| `LC-04` | not run | 2 s / 4 s boundary not measured |
| `LC-05` | pass | Long Press in `LOCAL` gives `PAIRING`, slow blink, window and code |
| `LC-06` | pass | Long Press in `OPERATIONAL` gives `PAIRING` |
| `LC-07` | not run | Held press not measured |
| `LC-08` | not run | Debounce not measured |
| `LC-09` | pass | Slow blink measured at 1 Hz; on in `OPERATIONAL`; off in `LOCAL` |
| `LC-10` | pass | `Output State` kept `ON` in `PAIRING` |
| `MT-01` | pass | Two `Fabric`s: Google Home (`0x6006`) and the HA `Matter Server` (`0xFFF1`); no `LOCAL` during commissioning |
| `MT-02` | pass with note | Vendor still showed `PSMD` in Home Assistant; the source now sets `Consius AB`, which needs a re-interview |
| `MT-03` | pass | Control from Home Assistant follows |
| `MT-04` | pass with note | Identify is received and logged; no visible reaction, open in `TBD-37` |
| `MT-05` | pass | `Decommissioning`, `reboot-count = 1`, `Fabrics at Power-up = 0`, `LOCAL`, no Wi-Fi |
| `MT-06` | not run | Needs exactly one `Fabric`; the Android app leaves two. `MT-11` covers the same delete |
| `MT-07` | not run | The second Home Assistant delete path was not run |
| `MT-08` | pass | No PSMD node left in the `Matter Server` |
| `MT-09` | pass | Window closed after 3 min; back to `OPERATIONAL`, LED on, HA still works |
| `MT-10` | pass | Reachable from Home Assistant after a power cycle |
| `MT-11` | pass with note | Google fabric removed, then Delete: `0` fabrics, Wi-Fi erased, window, `LOCAL`; the removal lines were not captured because the monitor was opened later |

### Run 2026-11-28 (M5)

| Field | Value |
|---|---|
| Date | 2026-11-28 |
| Firmware | `feat/m5-measurement-in-matter`, built via the `esp-idf` MCP; ESP-IDF 6.1, ESP-Matter 1.6.1, `esp32c6` |
| Board | ESP32-C6 development board, MAC `40:4C:CA:57:EC:7C` (`PSMD-DEV-404CCA57EC7C`) |
| Plan | `MV-01`–`MV-07` |
| Result | 7 pass |

| Case | Result | Note |
|---|---|---|
| `MV-01` | pass | Flash erased first; `Commissioning complete` over BLE from the Companion app, two `Fabric`s (Google `0x6006`, HA `Matter Server` `0xFFF1`), `OPERATIONAL`; the switch and seven measurement entities appear in Home Assistant, none unavailable |
| `MV-02` | pass | `Output State = OFF`: `V=0 … F=0`, seven entities at 0 |
| `MV-03` | pass | `Output State = ON`: 230 V, 0.87 A, 180 W, 200 VA, 87.15 var, 0.90, 50 Hz; a switch-on shorter than one 5 s MU cycle shows no new values (expected, `TBD-C11`) |
| `MV-04` | pass | `psmd_measure` lines 5000 ms apart and `IM:ReportData` (226–243 B) to the `Matter Server` at 5000 ms, also when the value is unchanged; HA's `last_updated` does not move, which the plan allows |
| `MV-05` | pass | `PAIRING` at 753 518 ms, silent until the timeout at 933 578 ms (exactly 180 s), then `OPERATIONAL` and values plus reports back at 936 548 ms |
| `MV-06` | pass | Matter Server node view: device types `0x010A` + `0x0510` on endpoint 1; `0x0090` with `ALTC`, `PowerMode = 2`, `NumberOfMeasurementTypes = 7`, the seven attributes and `FeatureMap = 2`; `0x009C` with `TREE`, `FeatureMap = 2`, no endpoint lists |
| `MV-07` | pass | Restart (`RST`): `Fabrics at Power-up = 2`, `OPERATIONAL at Power-up`, no QR code, measurement and reports resume within 4.5 s; the simulated energy restarts at 0 (RAM, `TBD-12`) |

Notes: the `Accuracy` entry is the placeholder for the MU calibration
(`TBD-28`), and unplugging the monitor's USB cable does not power-cycle this
board (it kept running); `RST` was used for `MV-07`. In Home Assistant the
active power is under Sensors and the other six instantaneous values under
Diagnostics; that is Home Assistant's own grouping (`TBD-C25`). The `Matter
Server` node view showed the regulatory country code as `X`; the device stores
only a two-character code, so it is the controller's `XX` placeholder
(`TBD-C24`).

A failed case is recorded as an open question or gap in
[`../../docs/questions.md`](../../docs/questions.md) when it needs a decision, and the result of
the increment is recorded in the firmware increment table in
[`../../docs/project.md`](../../docs/project.md) §4.

### Run 2026-12-09 (M6)

| Field | Value |
|---|---|
| Date | 2026-12-09 |
| Firmware | `main` at `8f54ccf`, built via the `esp-idf` MCP; ESP-IDF 6.1, ESP-Matter 1.6.1, `esp32c6` |
| Board | ESP32-C6 development board, MAC `40:4C:CA:57:EC:7C` (`PSMD-DEV-404CCA57EC7C`) |
| Home Assistant | 2026.12.0, Home Assistant Container, `ghcr.io/matter-js/matterjs-server:1.5.2` (`matter.js/0.18.1`) |
| Plan | `EV-01`–`EV-07` |
| Result | 7 pass; notes below |

The flash was **not** erased before the run, so `EV-01` ran on a device that
already had two `Fabric`s and a stored energy value (`TBD-32` covers the node
left in the `Matter Server`).

| Case | Result | Note |
|---|---|---|
| `EV-01` | pass | Endpoint 1 lists `0x0090`, `0x0091` and `0x009C`; `FeatureMap` of `0x0091` = `0x0005`; `CumulativeEnergyImported` `{0: 113500}` mWh; `Accuracy` with `MeasurementType = 14` (ElectricalEnergy) and one range; `CumulativeEnergyReset` absent and no accepted/generated commands. HA shows the energy entity, nothing `unavailable`. Read from the Matter integration diagnostics, because the `Matter Server` web UI is not published on port 5580 in this Container installation. |
| `EV-02` | pass | `Output State = OFF` for 28 s: `E=250 mWh` unchanged, `P=0 mW`, one `psmd_measure:` line every 5000 ms |
| `EV-03` | pass | Short Press and then the HA entity both gave `P=180000 mW` and +250 mWh per 5 s (1750 → 2750 mWh in the log, 0.016 → 0.107 kWh in HA); `OFF` again gave `P=0` and `E` frozen |
| `EV-04` | pass | `PAIRING` 180.06 s with no `psmd_measure:` line; back to `OPERATIONAL` 3.0 s after the window closed; `E` 3250 → 12500 mWh, i.e. 37 × 250 mWh including the whole window |
| `EV-05` | pass with note | `IM:ReportData` every 5000 ms, also unchanged; energy reported when it changes. `last_reported` does **not** move for unchanged values (HA 2026.12.0), so the log is the evidence (`TBD-46`) |
| `EV-06` | pass with note | Power cycle with the output on: the first sample after boot was `E=16000 mWh`, i.e. the stored total, and it stayed there with `Output State = OFF`. The `psmd_mu: Restored accumulated energy` line was missed because the serial capture started about 1.5 s into the boot (USB re-enumeration); the value continuity is the evidence |
| `EV-07` | pass | No reset button or service and no writable energy attribute in HA (the three hidden entities are `Reboot count`, `Uptime`, `Wi-Fi RSSI`); `CumulativeEnergyReset` absent in the node (`TBD-38`) |

**`TBD-46`** came out of `EV-05`: Home Assistant does not move `last_reported`
for an unchanged Matter attribute value, in contrast to the expectation the
plan had, so `MV-04` and `EV-05` now use the log as the cadence evidence.

