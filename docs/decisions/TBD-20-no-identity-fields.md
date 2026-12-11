# TBD-20 – Should the data model's fields, types and scaling be confirmed and documented per field?

- **Status:** Decided
- **Source:** K5
- **Date:** 2026-12-11

## Question

Should the data model's fields, types and scaling be confirmed and documented
per field?

## Decision

The measured values and `Output State` are documented per field with type, unit,
Matter attribute, reporting and persistence in [`../specification.md`](../specification.md)
§11; the field types are the fields of `psmd_measurement_t`.

The original model's identity and naming fields (`mac_address`, `friendly_name`,
`location`, `geolocation`) are not PSMD's and are removed from the data model:

- `mac_address` becomes the per-unit `SerialNumber` at first boot (`TBD-30`).
- `friendly_name` and `geolocation` belong to Home Assistant, which names the
  device and knows where it is.
- `location` is Matter's `Location` attribute on Basic Information; it keeps its
  default (`TBD-30`), and any area assignment is Home Assistant's.

## Why

None of the four is a value PSMD measures, stores or reports, and none has a
Matter attribute of its own in the data model. Keeping them made the data model read as if the device carried identity
and naming data it never had.
