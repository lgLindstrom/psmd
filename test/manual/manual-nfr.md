# Manual test plan – non-functional requirements

**Power Switch and Measurement Device (PSMD)**

> Related: [`../../docs/specification.md`](../../docs/specification.md),
> [`../../docs/project.md`](../../docs/project.md), [`README.md`](README.md),
> [`manual-m5-measurement.md`](manual-m5-measurement.md)

> **Owner:** the manual tests that verify the non-functional requirements in
> `specification.md` §10 that no host test or Unity test can see.
> **Read when needed:** before and while testing a build on the development
> board, and when recording the result.

## 1. Scope

Covers the non-functional requirements in
[`../../docs/specification.md`](../../docs/specification.md) §10:

- `REQ-N-001`: the firmware image fits the `ota_0` slot (`TBD-41`).
- `REQ-N-004`: the device runs in `OPERATIONAL` without restarting or losing
  reports.

`REQ-N-002` (report cadence) and `REQ-N-003` (resume after `PAIRING`) are already
cases in [`manual-m5-measurement.md`](manual-m5-measurement.md) `MV-04` and
[`manual-m6-energy.md`](manual-m6-energy.md) `EV-04`.

Not covered: electrical safety, EMC, the environment and power consumption —
they belong to [`../../docs/hardware.md`](../../docs/hardware.md) (`GAP-07`).
Memory is not covered: the firmware logs no free-heap value, so a leak would
show up here only as a restart.

## 2. Preconditions

Everything is in [`README.md`](README.md) *Common preconditions*, plus:

| Item | Value |
|---|---|
| Firmware | This repository, built via the `esp-idf` MCP: `build_project` for `NFR-01`, then flashed. |
| Home Assistant | PSMD paired and in `OPERATIONAL`, device page open. |
| Flash | Any state; no case needs an erased board. |

## 3. Test cases

| ID | Purpose | Steps | Expected result | REQ |
|---|---|---|---|---|
| **NFR-01** | The image fits the `ota_0` slot | Build with `build_project` on the `esp-idf` MCP. Read the reported application binary size and compare it with the 0x1E0000 B of `ota_0` in [`../../partitions.csv`](../../partitions.csv). | The image is smaller than 0x1E0000 B. Record the size and the share of the slot; the image of 2026-12-10 was 1 870 992 B, 95 %. An image at or above the slot size cannot be offered over OTA and blocks the increment. | `REQ-N-001` |
| **NFR-02** | Steady `OPERATIONAL` for one hour | Leave the device in `OPERATIONAL` with a load or with `Output State = OFF` for 60 min, serial monitor open, Home Assistant on the device page. | `psmd_main` logs no `rst:` reason after the start of the run, `Reboot count` and `Uptime` in Home Assistant show one continuous session, and an `IM:ReportData` arrives every 5 s throughout. A reboot or a silent period of more than two cycles fails the case. | `REQ-N-004` |

## 4. Known pitfalls

- `Uptime` and `Reboot count` are Matter's Basic Information/General
  Diagnostics entities and are hidden by default in Home Assistant; enable them
  or read them from the `Matter Server` node view (`EV-07`).
- The image size grows with every increment; the slot has about 5 % left. A new
  feature that does not fit is an OTA problem (`TBD-41`), not a test failure.
- A power cut during the run is not a restart by the firmware; note it and
  restart the hour, or use a run with the output off.
