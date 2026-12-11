# TBD-24 – Where does the commissioning code/QR come from, and when can it be printed in the manual?

- **Status:** Decided
- **Source:** K1, K2
- **Date:** 2026-12-11

## Decision

A shipped PSMD carries its **own** commissioning payload: a per-unit passcode
and discriminator, provisioned at production, printed on a **label affixed to
the device**. The code is not printed or displayed at runtime, and the printed
manual only says where to find it.

The development board and development builds keep CHIP's test payload (all
units identical) and keep printing the codes to the serial log whenever a
commissioning window opens; that log is how the manual test plans read the code.

Production provisioning and the label itself are open (`TBD-48`).

## Why

A shared code for all units is not conformant. Matter 1.6 Core §5.1.7 (PDF
page 293) requires, for a device that cannot generate a dynamic passcode, that
"a random passcode with 27 bits of entropy SHALL be generated and used for each
individual device", that it is not derived from public information and that the
PAKE verifier is stored in the device. Matter Core §5.1.1.5 (PDF page 280) states that
"Manufacturers SHALL NOT use a common discriminator value for all devices".
A code printed in a shared manual cannot satisfy either rule, because the manual
is one document for every unit.

Matter Core §5.7.6 (PDF page 366) allows the code on a label affixed to the device, so the
sticker is the conformant place: "Devices SHALL include the Manual Pairing code
on-device or in packaging", and the QR code SHOULD be next to it. Once the code
is on a label, nothing needs to print it at run time.

The development board is not a product, so it keeps the test payload and the
log line that the test plans depend on.

Sources: Matter 1.6 Core `23-27349-011`, paragraphs 5.1.1.5, 5.1.7 and 5.7.6, as extracted
in `docs/lookup/matter-1.6.1/text/`. The extracts are Matter 1.6, one revision
before the 1.6.1 the firmware targets; check the same paragraphs in 1.6.1 before
relying on them for certification.
