# Manual test plan – OTA firmware update

**Power Switch and Measurement Device (PSMD)**

> Related: [`../../docs/project.md`](../../docs/project.md), [`../../docs/specification.md`](../../docs/specification.md),
> [`../../docs/decisions/TBD-41-ota-firmware-update.md`](../../docs/decisions/TBD-41-ota-firmware-update.md),
> [`../../docs/manual.md`](../../docs/manual.md), [`README.md`](README.md)

> **Owner:** the manual tests that verify Matter OTA from Home Assistant (M8,
> `TBD-41`).
> **Read when needed:** before and while testing an OTA build on the
> development board, and when recording the result.

## 1. Test card (blank)

Fill in one card per run. It is the record of the run; leave it blank in the
repository.

| Field | Value |
|---|---|
| Date | |
| Tester | |
| Board MAC | |
| v1 firmware (commit, build time) | |
| v2 firmware (commit, build time) | |
| Home Assistant version | |
| `Matterjs Server` version | `ghcr.io/matter-js/matterjs-server:1.5.2` |
| `enable_test_net_dcl` | |
| OTA image (name, size, SHA-256) | |
| Board before `OTA-01` | |

| Case | Result | Note |
|---|---|---|
| `OTA-01` | | |
| `OTA-02` | | |
| `OTA-03` | | |
| `OTA-06` | | |
| `OTA-08` | | |
| `OTA-09` | | |

## 2. Scope

Covers [`../../docs/specification.md`](../../docs/specification.md) §15 and
`REQ-F-009` for **OTA only** (M8, `TBD-41`):

- The OTA Software Update Requestor (`0x002A`) on the root endpoint, and the
  update entity Home Assistant creates for it.
- The update offer from Home Assistant's Matter Server, which serves the Matter
  OTA image over BDX. With `enable_test_net_dcl` the server imports `.ota` files
  from `/config/updates`; the vendor and product IDs are the CSA test IDs
  `0xFFF1`/`0x8000` (`TBD-30`).
- The image: `build/psmd.bin` wrapped by
  [`../../scripts/make_ota_image.py`](../../scripts/make_ota_image.py) with a
  higher `SoftwareVersion`, SHA-256 and the same vendor/product.
- Apply, reboot, confirmation (`esp_ota_mark_app_valid_cancel_rollback()`),
  rollback when the new image does not confirm, and power loss during the
  download.
- The `Operation Mode LED1`: `Fast Blink` while downloading or applying,
  and for 10 s after a failure. `Operation Mode LED0` is not on the development board
  (`GAP-02`), so the inverted failure pattern is not visible.

Not covered: Matter commissioning itself (see
[`manual-matter.md`](manual-matter.md)), measurement and energy (see
[`manual-m5-measurement.md`](manual-m5-measurement.md) and
[`manual-m6-energy.md`](manual-m6-energy.md)), updating the `MU` (`TBD-42`), and
production image signing (`TBD-44`).

## 3. Preconditions

Everything in [`README.md`](README.md) *Common preconditions*, plus:

| Item | Value |
|---|---|
| Board | ESP32-C6, flash erased: no `Fabric`, no Wi-Fi credentials, no stored energy. |
| v1 firmware | This repository's OTA build (`CONFIG_ENABLE_OTA_REQUESTOR=y`), version 1 / `0.1.0`, flashed via the `esp-idf` MCP. |
| v2 firmware | The same code with `CONFIG_DEVICE_SOFTWARE_VERSION_NUMBER=2` and `CONFIG_APP_PROJECT_VER="0.2.0"`, built but **not** flashed. |
| OTA image | `build/psmd-0.2.0.ota`, created by `python3 scripts/make_ota_image.py` after the v2 build. |
| Repeats | An offer is not consumed by a failed attempt: run `OTA-06` and `OTA-09` on the v1→v2 offer before `OTA-03`. After a successful update, bump to `0.3.0` and build a new image for another attempt. |
| Home Assistant | The Matter integration and its Matter Server app. Enable **test-net DCL usage** (`enable_test_net_dcl`) in the app configuration and restart it: the app then serves local `.ota` files from `/config/updates`. |
| Home Assistant files | Access to the Home Assistant configuration directory (Samba, File editor or SSH) to copy the image into `/config/updates`. |
| Serial monitor | Open on the board's USB port, 115200 baud, with timestamps. |

The version bump is a release action, not a firmware change: edit
`CONFIG_DEVICE_SOFTWARE_VERSION_NUMBER` and `CONFIG_APP_PROJECT_VER` in
`sdkconfig.defaults`, then regenerate the live `sdkconfig` from it (delete
`sdkconfig`, run `set_target esp32c6` through the MCP, build), otherwise the
existing `sdkconfig` keeps the old values. Restore `1` / `0.1.0` and rebuild
after the test; do not commit the bumped values.

## 4. Expected OTA state

| Stage | Serial (`psmd_main`) | `Operation Mode LED1` | Home Assistant |
|---|---|---|---|
| Offer | – | mode's pattern | Update entity: `0.2.0` available |
| Download | `OTA: download in progress` → `download complete` | `Fast Blink` | Updating, progress |
| Apply and reboot | `OTA: apply in progress` → `apply complete` | `Fast Blink` | Device restarts |
| First boot of the new image | `OTA image state: PENDING_VERIFY` → `OTA image confirmed` | mode's pattern | Version `0.2.0`, up to date |
| Normal boot afterwards | `OTA image state: VALID` | mode's pattern | Version `0.2.0` |
| Failed/aborted | `OTA: download failed` / `download aborted` / `apply failed` | `Fast Blink` for 10 s, then the mode's pattern | Update failed; retry possible |

`OTA image state: UNDEFINED` or `VALID` is normal for a slot flashed with
`esptool`; only `PENDING_VERIFY` means a new image is waiting for confirmation.

## 5. Test cases

`OTA-06` and `OTA-09` use the v1→v2 offer; run them before `OTA-03` (see §3).
The other cases can run in any order.

| ID | Purpose | Steps | Expected result | REQ |
|---|---|---|---|---|
| **OTA-01** | Baseline and requestor | Start from the erased board. Flash v1 and pair it (`MT-01`). Open the `Matter Server` node view (port 5580) and Home Assistant's device page. | HA shows version `0.1.0` and an update entity. Endpoint 0 lists `OtaSoftwareUpdateRequestor` (`0x002A`) with `UpdatePossible = true` and `UpdateState` idle. No update is offered. | `REQ-F-009`, `TBD-41` |
| **OTA-02** | Update offered | Put `psmd-0.2.0.ota` in `/config/updates`; restart the Matter Server app so the file is imported (it is deleted from the directory after import). Force a check with `homeassistant.update_entity` on the PSMD update entity. | The update entity shows `0.2.0` as `latest_version` and offers install; the device is still on `0.1.0` and keeps running. | `REQ-F-009` |
| **OTA-03** | Successful update | Press install on the update entity. Watch the serial log and `Operation Mode LED1`. Do not touch the board. | The log follows §4; `Operation Mode LED1` fast-blinks during download and apply. The device restarts, logs `PENDING_VERIFY` then `OTA image confirmed`, reconnects, and HA shows `0.2.0` with the update entity up to date. The `Fabric` survives; no re-pairing. | `REQ-F-009` |
| **OTA-06** | Power loss during download | Start the v1→v2 update (or the current offer). When the log shows `OTA: download in progress` (or `Operation Mode LED1` starts fast-blinking), remove power. Restore power. | The board boots the version it had before the attempt (`OTA image state: UNDEFINED` or `VALID`), the `Fabric` and the measurement still work, and no partial image boots. The update can be offered and installed again. | `REQ-F-009`, `TBD-41` |
| **OTA-08** | A confirmed image survives a power cycle | After `OTA-03` (or another successful update), power-cycle the board. | The board boots the new version, logs `OTA image state: VALID`, does not roll back and does not need a new pairing. | `REQ-F-009` |
| **OTA-09** | Failure indication | Start an update and stop the Matter Server app (or disconnect Home Assistant's network) during the download. Wait up to 5 min: the requestor's watchdog declares the stalled transfer failed. Restore the server after that. | The log shows `OTA: download failed` or `download aborted`. `Operation Mode LED1` fast-blinks for 10 s, then returns to the mode's pattern (`On` in `OPERATIONAL`). The device stays on the old version; a retry works. `Operation Mode LED0` is absent (`GAP-02`). | `REQ-F-009`, `TBD-41` |

`OTA-04`, `OTA-05` and `OTA-10` are not PSMD tests: the equal/lower-version and
vendor/product matching, and the fabric/provider access, are Matter's, not PSMD
code. `OTA-03` covers PSMD's side: the provider offered `0.2.0` to a device
reporting version 1, and only because the image's vendor/product matched the
device's.

`OTA-06`'s download is ESP-Matter/connectedhomeip and ESP-IDF's `esp_ota`; the
power-loss safety comes from the two-slot partition table (`partitions.csv`),
which is ours. It is a one-time integration and safety check of `REQ-F-009`, not
a regression test for application code.

`OTA-07` is not a PSMD test: the rollback is ESP-IDF's bootloader
(`CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`); PSMD's only part is the confirmation
call, and `OTA-08` covers that a confirmed image survives a power cycle. A
deterministic negative check would need a throwaway build that restarts before
`confirm_ota_image()`, not a one-second race.

## 6. Known pitfalls

- `sdkconfig` is generated: changing `sdkconfig.defaults` alone does not change
  an existing `sdkconfig`. Regenerate it (delete `sdkconfig`, `set_target
  esp32c6`, build) or set the two values with `menuconfig`. Forgetting this
  produces a v2 image whose firmware still reports version 1.
- The numeric version and the string must be bumped together. The OTA header
  carries both; a mismatch between the image and the firmware it contains makes
  the new image fail its confirmation and roll back.
- The image's vendor and product must match the running firmware. With the CSA
  test IDs, use `0xFFF1`/`0x8000`; `TBD-30` keeps them until the product has its
  own.
- Home Assistant's update entity checks the DCL periodically; a local image
  needs `enable_test_net_dcl`, a restart of the Matter Server app, and usually a
  forced `homeassistant.update_entity` check.
- The Matter Server deletes a successfully imported `.ota` from
  `/config/updates`. Keep a copy on the host for a retry.
- The dev board has only `Operation Mode LED1` (`GAP-02`): OTA shows `Fast Blink` on it, and a
  failure shows the same for 10 s. The full `TBD-43` pattern needs `Operation Mode LED0`.
- `OTA image state: UNDEFINED` or `VALID` on a normally flashed slot is
  expected; only `PENDING_VERIFY` on the first boot after an update is the
  confirmation point.
- A power cut during the download leaves the old slot intact; a power cut on the
  first boot of the new image is rolled back by the bootloader. Both are ESP-IDF
  behavior; the confirmation call is covered by `OTA-08`.
- A stalled download is not declared failed immediately: the requestor watchdog
  is 300 s (`esp_matter_ota_requestor_set_config()`); until it fires, `Operation Mode LED1`
  shows the OTA-active pattern. Without that call the default is 6 h.
- Energy is not part of this plan, but the simulated `MU` keeps it in NVS
  (`TBD-12`); an OTA restart must not reset it.
