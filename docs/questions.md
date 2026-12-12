# Open questions and gaps – PSMD

Open questions and known gaps, with **where they come from**. Every new open
question gets an ID (`TBD-NN`) and a source. IDs are assigned once and are
flat: they are not renumbered when a heading or an area changes, so a
reference stays valid. When a question is decided, it moves to its own record
in [`decisions/`](decisions/README.md) and the affected documents are updated
at the same time. External sources (Matter, Home Assistant) are completed with
a link or a version when they are verified.

`TBD-CNN` is a legacy form used by some older records; it is still a valid ID
and stays unchanged.

> Related: [`manual.md`](manual.md), [`glossary.md`](glossary.md),
> [`specification.md`](specification.md), [`decisions/`](decisions/README.md)

> **Owner:** open questions and known gaps with source (`K1`–`K6`).
> **Read when needed:** the document the question or gap concerns – search on
> the ID or the topic instead of reading the whole file.

## Statuses

| Status | Meaning |
|---|---|
| **Open** | The question is identified but not started. |
| **To investigate** | Someone needs to establish the facts, e.g. in the Matter specification. |
| **Awaiting decision** | Material exists or is needed, but a decision has to be made. |
| **Closed** | Decided; its record is in [`decisions/`](decisions/README.md) when the answer needs one, and the outcome is applied in the relevant document. |

## Sources (where the questions come from)

| ID | Source | Description |
|---|---|---|
| **K1** | The product owner | Answers and requirements from the project discussion (2026-11-04 onwards). |
| **K2** | The Matter specification | The Matter specification and its behavioral requirements. |
| **K3** | Home Assistant | Home Assistant's `Matterjs Server` and integration flow. |
| **K4** | Product requirements / electrical safety | Requirements on function, ratings and safety. |
| **K5** | Document drafts | Questions that arose while writing the manual. |
| **K6** | Terminology | Term choices that need confirmation. |

## Open questions

### Connectivity and Matter

| ID | Question | Source | Affects | Status / next step |
|---|---|---|---|---|
| TBD-32 | Is it a relevant case for PSMD that another controller or service has also commissioned the device (a second `Fabric`), and how should PSMD behave when one `Fabric` is removed while another remains? | K1, K3 | `specification.md` §4, §9, §12, `test/manual/manual-matter.md`, `main/app_main.cpp` | Awaiting decision. Matter allows several administrators and any of them can open a commissioning window, while the manual and `REQ-F-006` name only Home Assistant, so the case is possible even if it is not a supported use. Seen 2026-11-25: a delete in Home Assistant removed one `Fabric`, the device kept another (`Fabrics at Power-up = 1`, `Fabric already commissioned`) and was not commissionable again. `main/app_main.cpp` now keeps `OPERATIONAL` until the last `Fabric` is removed, then erases the Wi-Fi credentials, opens a window and enters `PAIRING`, and it logs `Fabric removed (<n> left)`; whether that is the behavior the product should have, and whether multi-admin should be allowed at all, is undecided. After a full factory reset (`Fabrics at Power-up = 0`) in `PAIRING`, Home Assistant still showed the old device and would not continue, so that block is in the `Matter Server` node list, not on the device. Home Assistant's own issue `home-assistant/core#174891` (HA 2026.6, Matter Server 1.1.1) documents that delete under Settings, Devices and Services, Devices leaves the node in the fabric, and that a factory reset before the node is removed leaves an orphan node; the correct path is the Matter integration's device list, and an orphan is removed in the `Matter Server` web UI. Seen 2026-11-25: one pairing produced two `Commissioning completed successfully` lines and a new window 1.3 s after the first, so the device ended with two `Fabric`s; the first attempt had failed on a failsafe timeout before that. The user pressed "Add device" once, and the second window could only have been opened by the administrator that the first commissioning had just created, so the double commissioning is the controller's; the third session also wrote a different regulatory country code (`XX`) than the first two (`SE`), which suggests a different commissioner client rather than a plain retry. Pairing cannot be done from the Home Assistant web UI, because commissioning needs Bluetooth; the Companion app was used, and its flow may add the phone's ecosystem as a second administrator, which would make two different fabrics expected. `main/app_main.cpp` now logs one line per `Fabric` (index, compressed fabric ID, fabric ID, node ID, vendor ID) at `Power-up`, when a window opens, after `Commissioning complete` and after a removal, so two entries of the same `Fabric` can be told from two controllers. Read 2026-11-26: the two entries are different controllers – index 1 with vendor `0x6006` (Google, compressed `0x3C423E297FB0A2BB`) and index 2 with vendor `0xFFF1` (Home Assistant's `Matter Server`, fabric 1, compressed `0x4B2AED2DFF0D1A26`). The Android Companion app commissions through Google Home because Android's Matter commissioning is provided by Google Play Services (the Home Mobile SDK) and the app cannot do BLE itself; Google Home gets the first `Fabric` and then shares the device with Home Assistant as a second administrator, so two `Fabric`s are expected for that flow and no duplicate cleanup applies. If the compressed IDs turn out identical and both appeared in one window, removing the older entry would be a candidate; which entry to keep must be decided first, and nothing is removed today. Matter requires the device to support at least five fabrics (`SupportedFabrics` in Operational Credentials is mandatory with the range 5–254), so a single-admin device, or a device that deletes a fabric it did not create, is not an option; the extra fabric can only be removed by its administrator (`RemoveFabric`) or by a factory reset. |
| TBD-35 | From the user's side, how is PSMD removed completely – including a `Fabric` created by the Android Companion app's Google Home flow – and how is the factory reset made discoverable? | K1 | `manual.md` §6.1, §6.4, §6.5, §9, `test/manual/manual-matter.md` | Awaiting decision. Removing PSMD in Home Assistant removes only Home Assistant's `Fabric`; the Google Home `Fabric` from the Android flow stays and the device remains `OPERATIONAL` and commissioned, which the user cannot see. Home Assistant's own documentation gives a path inside Home Assistant: Settings > Connectivity > Matter > Devices > the device > ⋮ > Manage fabrics lists the other controller (for example Google LLC) and removes it, and ⋮ > Delete then removes Home Assistant's own; the Android flow and the delete dialog do not point this out. The only total removal without Home Assistant is the `Factory Reset` (`Long Press` in `PAIRING`, `MT-05`). Position 2026-12-11: the second `Fabric` that the Home Assistant Android app produces is a Home Assistant/Companion defect - Home Assistant should add one `Fabric` only - not a PSMD defect, so PSMD documents the removal path instead of working around it. A `Factory Reset` clears the device's `Fabric`s but not the stale node in Home Assistant or the `Matter Server`, which still blocks a new pairing (seen 2026-11-25). `manual.md` §6.5 now carries the removal note and §9 a troubleshooting row; still open: the removal of the Google Home `Fabric` in the manual, and whether the factory reset needs to be more discoverable. The unrequested second `Fabric` is reported upstream, home-assistant/android#8093, 2026-12-11. |
| TBD-37 | **New feature (not implemented):** Should a Matter `Identify` request make the device do something visible, and with which pattern? | K1 | `manual.md` §5.1, `specification.md` §6, `test/manual/manual-matter.md`, `main/app_main.cpp` | Noted, awaiting decision; not current behavior. Home Assistant sends `Identify` (seen 2026-11-26: `Identify: type 0` then `type 1` after 22 s), but `app_identification_cb` only logs, so nothing happens on the device and `MT-04` says no LED change is required. The visible pattern is decided in [`TBD-43`](decisions/TBD-43-led0-and-led1-mode-patterns.md): both LEDs for `Operation Mode` use `Fast Blink` in phase while Identify is active, and the mode's pattern returns afterwards. Remaining: (1) what HA sends and for how long (`IdentifyTime`, repeated presses, `StopEffect`/`TriggerEffect`, and whether the cluster's `IdentifyTime` countdown stops it); (2) whether `TriggerEffect` is implemented, since Matter requires all effect identifiers if it is advertised, or only the mandatory `Identify` command; (3) whether `IdentifyType` is `VisibleIndicator` and which cluster revision and attributes ESP-Matter exposes. |
| TBD-40 | **New feature (not implemented):** cancel pairing with a button press in `PAIRING`. Should a `Short Press` in `PAIRING` close the commissioning window and return to `LOCAL`/the previous mode without decommissioning? | K1 | `specification.md` §4–5, `manual.md` §4, `test/manual/manual-local-control.md`, `test/manual/manual-matter.md`, `docs/questions.md` | Noted, awaiting decision; **not** current behavior and **not** part of M6. Today `Short Press` in `PAIRING` has no effect (`LC-03`, `LC-10`, `REQ-F-002`); leaving `PAIRING` is a 3 min timeout (`MT-09`, `TBD-31`) or `Long Press`, and `Long Press` in `PAIRING` factory-resets + restarts (`MT-05`, `TBD-C21`). Must resolve conflicts before implementing: `LC-03`, `LC-10`, `MT-05`, `TBD-39`, and `TBD-C6` (decided: `Long Press` in `PAIRING` returns to `LOCAL`) vs `TBD-C21`. |
| TBD-42 | **New feature (not implemented):** firmware update of the `MU`, where Home Assistant transfers the image to PSMD with Matter BDX (Bulk Data Exchange). | K1 | `manual.md` §7.2, `specification.md` §15, `project.md` §4, `components/psmd_mu/`, `main/`, `partitions.csv` | Noted, awaiting decision; no update path exists for the `MU`, and its interface is still open (`TBD-28`). Before implementing, establish: (1) whether Home Assistant or the `Matterjs Server` can act as the BDX sender (an OTA Provider or a vendor-specific cluster), or whether a custom sender is needed; (2) whether the transferred image is a Matter OTA package or a raw `MU` image, and how it is signed and verified; (3) where the image is stored – 4 MB flash, no PSRAM, and the app partition has 8 % free; (4) how `MC` flashes the `MU` over `I2C`, and what happens at power loss, rollback and resume; (5) whether `Measurement` stops during the update, and what is shown in Home Assistant; the LED status is decided in [`TBD-43`](decisions/TBD-43-led0-and-led1-mode-patterns.md): `Fast Blink` on `Operation Mode LED0` and `Slow Blink` on `Operation Mode LED1`, with `Inverted Fast Blink` for a failure; (6) whether the function belongs to the product or only to the development board. |
| TBD-39 | When `Long Press` in `PAIRING` cancels commissioning, must the user remove PSMD's information in Home Assistant, and what exact method does Matter require? | K1, K3 | `specification.md` §4, `glossary.md`, `test/manual/manual-matter.md` | Awaiting verification. `manual.md` §6.5 now describes controller-side removal and §6.6 the device-side `Factory Reset`; the exact Home Assistant cleanup and the Matter method remain open (`TBD-C13`, `TBD-35`). `TBD-C21` covers the device-side `Long Press`/factory reset, not Home Assistant cleanup. |

### Security and updates

| ID | Question | Source | Affects | Status / next step |
|---|---|---|---|---|
| TBD-44 | Which image authentication should a production PSMD use, and how are the signing keys managed? | K1, K2 | `specification.md` §15, manufacturing | Open. The Matter OTA image carries a SHA-256 digest but no signature; authenticity rests on the OTA Provider being an authorized node on the fabric. Secure Boot v2 (and flash encryption) would make the bootloader reject an image not signed with PSMD's key and protect the DAC key, but it is irreversible and needs key management and a signed development/production split. Not part of `TBD-41` or M8; it blocks the production release. |
| TBD-45 | Should `Factory Reset` also restore the firmware version that was shipped with the device, in addition to erasing `Fabric`s, Wi-Fi credentials and settings? | K1 | `manual.md` §6.6, `specification.md` §4, §7, `partitions.csv`, `project.md` | Open. Current firmware (`esp_matter::factory_reset()`) erases `Fabric`s, Wi-Fi credentials and settings and restarts in `LOCAL`; the firmware version is unchanged. `partitions.csv` has only `ota_0`/`ota_1` and no factory app image, and `CONFIG_BOOTLOADER_FACTORY_RESET` is off, so a rollback needs a factory partition, bootloader configuration and a decision on which image it holds. Not part of M1–M8; decide before the production release. |
| TBD-48 | How are the per-unit passcode and discriminator provisioned at production, and how is the label produced and checked against them? | K1 | `specification.md` §12, §15, `project.md` §5 | Open. A shipped unit needs its own passcode with the PAKE verifier in its storage (Matter Core §5.1.7), its own discriminator (Matter Core §5.1.1.5) and a label with the matching QR and manual pairing code on the device (Matter Core §5.7.6), per `TBD-24`. Open: the provisioning path (a custom `CommissionableDataProvider`, factory NVS data), how the label is generated, and how label and device are verified to carry the same values. `manual.md` §12.1 keeps a placeholder for the label illustration until the label exists. Blocks the production release. |

### Measurement

| ID | Question | Source | Affects | Status / next step |
|---|---|---|---|---|
| TBD-28 | Where is the MU interface specification, and does it cover bus, address, register or command protocol, sample format, units, cycle and error handling? | K1 | `specification.md` §2, §8, §11, `GAP-02` | Awaiting the specification from the product owner. The sign convention for `preact` is part of it: `MC` passes the value through unchanged (`specification.md` §11). |
| TBD-38 | How is the accumulated energy reset from Home Assistant? | K1 | `specification.md` §8, `project.md` M6 | Deferred; no increment is blocked by it. Matter 1.6.1 has no writable cumulative-energy attribute and no reset command; HA's Matter integration exposes no vendor commands. Candidates: an HA Utility Meter on `CumulativeEnergyImported`, a vendor-specific command, or a physical reset gesture. |

### Hardware and electrical safety

| ID | Question | Source | Affects | Status / next step |
|---|---|---|---|---|
| TBD-13 | What type of connector do input and output have? | K1 (deferred), K4 | `manual.md` §4.2, §5.1, `hardware.md` | Awaiting decision |
| TBD-14 | Maximum load (A/W) and electrical safety rating? | K4 | `manual.md` §3, §12, `hardware.md` | Awaiting decision |
| TBD-15 | Should the device be intended for indoor use only? | K4 | `manual.md` §3, `hardware.md` | Awaiting decision |
| TBD-23 | How is the plug-in unit mounted? `TBD-C9` refers here. | K4 | `hardware.md` | Awaiting decision |
| TBD-25 | Should the device require a protective earth (grounded outlet)? | K4 | `manual.md` §3, `hardware.md` | Awaiting decision |
| TBD-26 | Which environment must the device tolerate: humidity, heat, storage and operating temperature? | K4 | `manual.md` §3, §8, §12, `hardware.md` | Awaiting decision |
| TBD-27 | Technical data: mains supply, dimensions and weight? | K4 | `manual.md` §12, `hardware.md` | Awaiting decision |

### Terminology

| ID | Question | Source | Affects | Status / next step |
|---|---|---|---|---|

### Architecture and data model

| ID | Question | Source | Affects | Status / next step |
|---|---|---|---|---|

## Decided questions

Decided questions are recorded one per file in
[`decisions/`](decisions/README.md); they keep their ID and are not listed
here.

## Gaps and next steps

Known gaps in the documentation and what has to be produced. It is a work list
– not established requirements. Open questions are handled above; decided
questions are in [`decisions/`](decisions/README.md).

| ID | Prio | Area | What is missing | Document |
|---|---|---|---|---|
| GAP-02 | High | Hardware/software | Pin map for the button, the LEDs and the `Output`, active level, pull-up/pull-down, debounce, the MU I2C interface (`TBD-28`), measurement ranges and calibration. The development board's pins and active levels are decided (`TBD-C20`); the production board's pin map and the debounce for the real button are still open. | [`specification.md`](specification.md) §14 |
| GAP-07 | Medium | Hardware document | [`hardware.md`](hardware.md) is a stub: connectors, electrical safety, environment and technical data are open (`TBD-13`–`TBD-15`, `TBD-23`, `TBD-25`–`TBD-27`). | [`hardware.md`](hardware.md) |
| GAP-08 | Medium | Requirements, production | No requirement or acceptance test covers the per-unit commissioning code and the label affixed to the device, which `TBD-24` decides: the code exists per unit, carries the PAKE verifier and is printed on the label, but `specification.md` §10 has no `REQ` for it and no test exists. The production check is open (`TBD-48`). | `specification.md` §10, §12 |
| GAP-09 | Medium | Specification, production | The specification has no section that owns production provisioning: `specification.md` §12 says the passcode and discriminator are provisioned at production and §15 covers security and updates, but neither describes provisioning or how the label is generated and checked against the device (`TBD-48`). | `specification.md` §12, §15 |

The order the gaps are worked in, with phases and exit criteria, is in
[`project.md`](project.md). This document only defines the IDs.
