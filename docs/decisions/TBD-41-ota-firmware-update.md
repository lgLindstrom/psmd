# TBD-41 – How should PSMD receive, verify and apply a firmware update, and what should the user see?

- **Status:** Decided
- **Source:** K1, K2, K3

## Question

OTA firmware update. How should PSMD receive, verify and apply a firmware
update, and what should the user see?

## Decision

PSMD updates over **Matter OTA**: the OTA Software Update Requestor cluster
(`0x002A`) on the root node endpoint, implemented by ESP-Matter 1.6.1. PSMD is
the requestor only; the OTA Provider is the Matter controller, in practice Home
Assistant's Matter Server. ESP HTTPS OTA and a vendor-specific update channel
are not used.

| Part | Decision |
|---|---|
| Enable | `CONFIG_ENABLE_OTA_REQUESTOR=y` in `sdkconfig.defaults`. ESP-Matter adds the requestor and provider-client clusters to the root endpoint in `esp_matter::start()` and starts the requestor on `kDnssdInitialized`; no application code is needed to start it. |
| Provider | Not in PSMD's firmware. Home Assistant's Matter Server (matter.js) serves the image over BDX: with `enable_test_net_dcl` it imports `.ota` files from `/config/updates`; a certified product uses the DCL. |
| Trigger | The update entity in Home Assistant. PSMD has no button or gesture for it. |
| Image | `build/psmd.bin` wrapped with `ota_image_tool.py create` from ESP-Matter's connectedhomeip: vendor `0xFFF1`, product `0x8000`, the release's numeric and string version, SHA-256. |
| Version | `CONFIG_DEVICE_SOFTWARE_VERSION_NUMBER` is the numeric `SoftwareVersion` and must increase with every image; `CONFIG_APP_PROJECT_VER` is the string (the hardcoded value in `CMakeLists.txt` must be replaced, step 4). The OTA header carries both. |
| Verification | The requestor decodes the Matter image header (magic, payload size) and writes the payload to the inactive slot; `esp_ota_end` validates the ESP-IDF app image (checksum and chip ID). The Matter SHA-256 digest is carried in the header but not verified on the device; the provider verifies the image it serves. Authenticity rests on the provider being an authorized node on the fabric; the image is not signed (`TBD-44`). |
| Rollback | `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y`; the app calls `esp_ota_mark_app_valid_cancel_rollback()` at the end of the boot sequence (board, Matter, mode, measurement and button started). ESP-Matter does not do it. |
| Power loss | The download writes the inactive `ota_0`/`ota_1` slot while the running app continues; `otadata` is written in two sectors. A reset before the confirmation rolls back to the previous slot. |
| LEDs | The requestor's update state drives the decided pattern (`TBD-43`): OTA in progress = `Operation Mode LED0` `Slow Blink`, `Operation Mode LED1` `Fast Blink`; failed = `Inverted Fast Blink` for 10 s. `Operation Mode LED0` does not exist yet (`GAP-02`), so the implementation shows the `Operation Mode LED1` half: `Fast Blink` while downloading or applying, and for 10 s after a failure. |
| Scope | A product feature, not only the development board. |

The image is applied with ESP-Matter's default `CONFIG_OTA_AUTO_REBOOT_ON_APPLY=y`
(5 s delay): after the image is applied the device restarts into it.

## Why this path

- It is the only path that matches the manual: the update is started from Home
  Assistant ([`manual.md`](../manual.md) §7.1), with no cloud service of PSMD's
  own and no URL or credentials to configure (`TBD-C15`).
- Home Assistant creates an update entity for a Matter device that has the
  requestor cluster, and its Matter Server is a working provider. A test-VID
  device is served from `/config/updates` when `enable_test_net_dcl` is on, so
  the feature can be tested before a production VendorID exists.
- ESP-Matter 1.6.1 ships the whole requestor (requestor, driver, BDX downloader,
  `OTAImageProcessorImpl`), so the firmware change is configuration, the
  rollback confirmation and the LED mapping.
- ESP HTTPS OTA would need an HTTPS server, a trust anchor and a way to point
  the device at it; that is a second update channel and contradicts the Home
  Assistant wording.

## Fit in the partition table

Measured on 2026-12-04 for `esp32c6`; the OTA options, the confirmation code
and the watchdog are the only differences:

| Build | `psmd.bin` | Free in the 1,966,080 B slot |
|---|---|---|
| Before OTA | 1,817,632 B | 148,448 B (7.6 %) |
| `CONFIG_ENABLE_OTA_REQUESTOR=y`, rollback and LED state in `app_main` | 1,870,992 B | 95,088 B (4.8 %) |

The requestor, confirmation, LED state and watchdog add 53,360 B. The Matter OTA wrapper
adds a header and a digest (well under 1 kB), so the image fits both 1.875 MB
slots. The headroom is small: a change that grows the image by more than about
93 kB needs an 8 MB flash decision before it is added.

## Implementation plan

The increment is `M8` in [`project.md`](../project.md) §4. It depends on M6, not
on M7, and can be built on the development board.

1. **Build gate.** Add `CONFIG_ENABLE_OTA_REQUESTOR=y` and
   `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y` to `sdkconfig.defaults`, build, and
   confirm the free space in the slot is still as measured above.
2. **Requestor.** Verify that the root endpoint serves `0x002A` with
   `UpdatePossible = true` and that Home Assistant creates an update entity.
3. **Rollback confirmation.** In `app_main`, at the end of the boot sequence,
   call `esp_ota_mark_app_valid_cancel_rollback()` when
   `esp_ota_get_state_partition()` reports `ESP_OTA_IMG_PENDING_VERIFY`; log the
   state on every boot.
4. **Version source.** Make the string in `CMakeLists.txt` come from
   `CONFIG_APP_PROJECT_VER` instead of the hardcoded `0.1.0`, so the number and
   the string are bumped together in `sdkconfig.defaults` per release.
5. **Image.** Add a small `scripts/make_ota_image.py` (or a documented command)
   that runs `ota_image_tool.py create` with `0xFFF1`/`0x8000`, SHA-256 and the
   two version values read from the same build's `sdkconfig` (never retyped),
   and writes `psmd-<version>.ota`.
6. **LED and log.** Map the requestor's update state (`kOtaStateChanged`) to the
   `TBD-43` pattern and one log line per state. `Operation Mode LED1` is driven now; the `Operation Mode LED0`
   half and the inverted failure pattern become complete when `Operation Mode LED0` arrives
   with `GAP-02`.
7. **Acceptance.** Test with the Home Assistant Matter Server
   (`enable_test_net_dcl`): the update appears and applies, the new version is
   reported and the fabric survives; a power cut during download leaves the old
   version running; a confirmed image survives a power cycle. The provider's
   equal/lower-version and vendor/product matching is Matter's, not PSMD's, and
   rollback of an unconfirmed image is ESP-IDF's; the successful update and the
   power cycle cover that PSMD reports the expected values and confirms the new
   image.

## What this leaves open

- `TBD-44`: production image authentication (Secure Boot v2, flash encryption
  and key management). It blocks the production release, not M8.
- `TBD-29`: the exact Home Assistant and Matter Server version on the test
  network. Local OTA needs `enable_test_net_dcl` and `/config/updates`.
- `TBD-42`: updating the `MU`. It shares the same 4 MB flash, and the requestor
  leaves about 95 kB in the app slot; the MU image store is not accounted for.
- With the CSA test VendorID/ProductID (`TBD-30`), Home Assistant only offers an
  image through the local test path; the DCL path needs a production
  VendorID/ProductID.
