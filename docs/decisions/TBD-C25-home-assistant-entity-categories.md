# TBD-C25 – Should the measured values appear as primary entities in Home Assistant rather than under Diagnostics?

- **Status:** Decided
- **Source:** K4

> Moved from the former combined decisions file; no decision date was recorded.

## Question

Should the measured values appear as primary entities in Home Assistant rather than under Diagnostics?

## Decision

Accepted as Home Assistant's classification: its Matter integration makes `ActivePower` a primary sensor and `Voltage`, `ActiveCurrent`, `ApparentPower`, `ReactivePower`, `Frequency` and `PowerFactor` `EntityCategory.DIAGNOSTIC` (`homeassistant/components/matter/sensor.py`); energy is primary. Matter has no entity category, so PSMD cannot influence it. The values and their history are the same in automations and dashboards, so PSMD accepts the grouping and documents it as expected; a change belongs upstream in `home-assistant/core`, or in a dashboard or template on the installation.
