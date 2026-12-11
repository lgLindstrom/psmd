# Decided questions – PSMD

One record per decision that needs its reasoning, with the question, the
decision, the source and the date. Other answers are values in the document they
govern. A question keeps its `TBD-NN` ID when it moves here from
[`../questions.md`](../questions.md), so the ID is assigned once and never
renumbered. The table keeps the order of the former combined decisions file.

> **Owner:** decided questions and the record of why.
> **Read when needed:** on the ID or the topic – each record is a separate
> file, so no need to read the whole directory.

## When a decision gets its own record

A question gets a record here when at least one is true:

- it is expensive or unsafe to reverse (safety, production, Matter conformance),
- it was chosen against a real alternative that will be questioned later,
- it fixes user-visible behavior in [`../manual.md`](../manual.md).

Otherwise the answer is a value: it goes into the document it governs
([`../specification.md`](../specification.md), [`../manual.md`](../manual.md), a
pin map) with the question's ID kept as a reference. Existing records are not
migrated; the rule applies to new questions.

## Record fields

A record keeps its ID and carries `Status`, `Source`, `Date`, and `Supersedes` /
`Superseded by` where a decision replaced an earlier one. A record is never
edited or deleted once decided: a changed decision is a new record that
supersedes it, with both pointing at each other; a clarified wording is edited in
place. The index marks a superseded record with strikethrough next to its
successor.

## Index

| ID | Question | Source | Record |
|---|---|---|---|
| TBD-C1 | Should measurement run in `LOCAL`? | K1 | [TBD-C1](TBD-C1-measurement-in-local.md) |
| TBD-C2 | Should measurement be active when `Output State = OFF`? | K1 | [TBD-C2](TBD-C2-measurement-when-output-off.md) |
| TBD-C3 | `Slow Blink` frequency? | K1 | [TBD-C3](TBD-C3-slow-blink-frequency.md) |
| TBD-C4 | `Fast Blink` frequency? | K1 | [TBD-C4](TBD-C4-fast-blink-frequency.md) |
| TBD-C5 | Should `Long Press` go to `PAIRING` from `OPERATIONAL` as well? | K1 | [TBD-C5](TBD-C5-long-press-from-operational.md) |
| TBD-C6 | Should `Long Press` in `PAIRING` return to `LOCAL`? | K1 | [TBD-C6](TBD-C6-long-press-in-pairing.md) |
| TBD-C7 | `Output State` at `Power-up`? | K1 | [TBD-C7](TBD-C7-output-state-at-power-up.md) |
| TBD-C8 | Which ESP-IDF version is the firmware built against? | K1 | [TBD-C8](TBD-C8-esp-idf-version.md) |
| TBD-C9 | Which Matter device types are used? | K4 | [TBD-C9](TBD-C9-matter-device-types.md) |
| TBD-C10 | How is `phase_delay` reported? | K4 | [TBD-C10](TBD-C10-phase-delay-reporting.md) |
| TBD-C11 | Which `Measurement Interval` should be used? | K4 | [TBD-C11](TBD-C11-measurement-interval.md) |
| TBD-C12 | Should measured values be reported as one struct with all values, or as standard attributes? | K2, K3 | [TBD-C12](TBD-C12-measured-values-as-attributes.md) |
| TBD-C13 | Matter, Home Assistant and provisioning (`TBD-01`–`TBD-09`): Pairing/Commissioning Timeout, Decommissioning, Factory Reset, Wi-Fi provisioning, behavior when Home Assistant is unreachable, Reconnect, multiple Fabrics and HA/Matter Server version. | K2, K3 | [TBD-C13](TBD-C13-matter-and-provisioning.md) |
| TBD-C14 | Should PSMD be a plug-in or permanently mounted unit? | K4 | [TBD-C14](TBD-C14-plug-in-or-fixed.md) |
| TBD-C15 | Does `LOCAL` require a cloud service or an internet connection? | K1 | [TBD-C15](TBD-C15-local-without-cloud.md) |
| TBD-C16 | Are measured values computed when no `Load` is connected? | K1 | [TBD-C16](TBD-C16-measurement-without-load.md) |
| TBD-C17 | Which hardware is the firmware developed and verified on? | K1 | [TBD-C17](TBD-C17-development-hardware.md) |
| TBD-C18 | How is PSMD developed before the hardware exists? | K1 | [TBD-C18](TBD-C18-simulation-before-hardware.md) |
| TBD-C19 | Which unit and scaling should the `PowerFactor` reporting of `phase_delay` use? | K2 | [TBD-C19](TBD-C19-power-factor-scaling.md) |
| TBD-21 | ESP-Matter recommends ESP-IDF v6.0.2, but PSMD builds on 6.1 (`TBD-C8`). Does the combination work, or should the IDF version be lowered? | K2 | [TBD-21](TBD-21-idf-6-1-vs-6-0-2.md) |
| TBD-C20 | Which pins does the development board use for the button, the `Operation Mode LED1` and `Output State`? | K1 | [TBD-C20](TBD-C20-development-board-pins.md) |
| TBD-C21 | How is decommissioning done, and what happens after the last `Fabric` is removed? | K1 | [TBD-C21](TBD-C21-decommissioning.md) |
| TBD-12 | Should energy measurement accumulate across a power loss (`Persisted State`)? | K4 | [TBD-12](TBD-12-energy-across-power-loss.md) |
| TBD-C22 | Who owns the accumulated energy? | K1 | [TBD-C22](TBD-C22-energy-ownership.md) |
| TBD-C23 | Which of the eight measured values are exposed? | K4 | [TBD-C23](TBD-C23-exposed-measured-values.md) |
| TBD-C24 | Where does the Matter regulatory country code come from, and should PSMD set or log it? | K4 | [TBD-C24](TBD-C24-regulatory-country-code.md) |
| TBD-C25 | Should the measured values appear as primary entities in Home Assistant rather than under Diagnostics? | K4 | [TBD-C25](TBD-C25-home-assistant-entity-categories.md) |
| TBD-31 | Which `Pairing Timeout` applies: the 3 min the manual states, or the 900 s commissioning window ESP-Matter opens at `Power-up` while the device has no `Fabric`? | K1 | [TBD-31](TBD-31-pairing-timeout.md) |
| TBD-33 | At `Power-up` without a `Fabric`, should PSMD be in `PAIRING` with a slow blink, or should the 900 s window wait for `Long Press` so that `LOCAL` (LED off) always means "not commissionable"? | K1 | [TBD-33](TBD-33-pairing-at-power-up.md) |
| TBD-34 | What should `Operation Mode` and the `Operation Mode LED1` show between the commissioning window closing (PASE rendezvous complete) and `CommissioningComplete` setting `OPERATIONAL`? | K1 | [TBD-34](TBD-34-mode-during-commissioning.md) |
| TBD-36 | Should PSMD erase the Wi-Fi credentials when the last `Fabric` is removed, or keep them as Matter does? | K1 | [TBD-36](TBD-36-wifi-credentials-on-last-fabric.md) |
| TBD-30 | Which values do the mandatory Basic Information attributes carry? | K1 | [TBD-30](TBD-30-basic-information-values.md) |
| TBD-43 | Which `Operation Mode`s and patterns should `Operation Mode LED0` and `Operation Mode LED1` show? | K1 | [TBD-43](TBD-43-led0-and-led1-mode-patterns.md) |
| TBD-41 | How should PSMD receive, verify and apply a firmware update, and what should the user see? | K1, K2, K3 | [TBD-41](TBD-41-ota-firmware-update.md) |
| TBD-29 | Which Home Assistant and Matter Server versions run on the test network? | K1, K3 | [TBD-29](TBD-29-home-assistant-matter-server-versions.md) |
| TBD-46 | Is the serial `IM:ReportData` line the accepted evidence for the 5 s report cadence? | K3 | [TBD-46](TBD-46-report-cadence-evidence.md) |
| TBD-19 | What do `PSMD`, `MDCB`, `MDB` and `DPS` stand for, and where are their responsibilities? | K5, K1 | [TBD-19](TBD-19-legacy-abbreviations.md) |
| TBD-47 | Which is the minimum Home Assistant version PSMD supports? | K1, K3 | [TBD-47](TBD-47-minimum-home-assistant-version.md) |
| TBD-16 | Should `Output State` be used, or `Relay State`/`Power State`? | K6 | [TBD-16](TBD-16-output-state-term.md) |
| TBD-20 | Should the data model's fields, types and scaling be confirmed and documented per field? | K5 | [TBD-20](TBD-20-no-identity-fields.md) |
| TBD-24 | Where does the commissioning code/QR come from, and when can it be printed in the manual? | K1, K2 | [TBD-24](TBD-24-commissioning-code.md) |
