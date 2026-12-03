# TBD-30 – Which values do the mandatory Basic Information attributes carry?

- **Status:** Decided
- **Source:** K1

> Moved from the former combined decisions file; no decision date was recorded.

## Question

Which values do the mandatory Basic Information attributes carry?

## Decision

Development values until the product has its own: `VendorName` `Consius AB`, `ProductName` `PSMD`, `VendorID` `0xFFF1` and `ProductID` `0x8000` (the CSA test IDs the test attestation carries), `HardwareVersion` 1/`1.0`, `SoftwareVersion` 1/`0.1.0`, and a per-unit `SerialNumber`, `PSMD-DEV-<base MAC>`, stored in NVS at first boot; `NodeLabel`/`Location` keep their defaults. Real IDs and a matching attestation are required before shipping; they are set in `CMakeLists.txt` and `sdkconfig.defaults`.
