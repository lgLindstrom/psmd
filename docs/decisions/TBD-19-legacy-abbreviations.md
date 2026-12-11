# TBD-19 – What do `PSMD`, `MDCB`, `MDB` and `DPS` stand for, and where are their responsibilities?

- **Status:** Decided
- **Source:** K5, K1
- **Date:** 2026-12-11

## Question

What do `PSMD`, `MDCB`, `MDB` and `DPS` stand for, and where are their
responsibilities?

## Decision

`PSMD` is **Power Switch and Measurement Device**, the device this project
builds; the name is already the title of every document.

`MDCB`, `MDB` and `DPS` are terms from an earlier draft. They do not belong to
this project, have no responsibilities here and are used nowhere. The data-model
fields built on them (`mdb_firmware`, `mdcb_firmware`, `mdb_app_id`) are dropped
from the remaining fields in [`../specification.md`](../specification.md) §11.

## Why

The old terms survived only in this question and in the field list of the data
model; every other document already used `PSMD`. A reader who meets them cannot
be sent anywhere they are defined, so they are removed rather than explained.
