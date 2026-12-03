# TBD-C24 – Where does the Matter regulatory country code come from, and should PSMD set or log it?

- **Status:** Decided
- **Source:** K4

> Moved from the former combined decisions file; no decision date was recorded.

## Question

Where does the Matter regulatory country code come from, and should PSMD set or log it?

## Decision

It comes from the `Commissioner`: `SetRegulatoryConfig` during `Commissioning`. ESP-Matter requires exactly two characters, stores the value in NVS and also applies it to the Wi-Fi regulatory domain, so it decides the allowed 2.4 GHz channels. PSMD has no country configuration and must not pin one: the product is sold in more than one country, and a default would also fix the radio's channel limits. Seen 2026-11-28: the `Matter Server` node view showed a one-character `X`; the device cannot hold a one-character value, so the display is an artefact of the `XX` placeholder ("not specified"), which is what a commissioner without a configured country sends. Fixing it is a controller setup step (country in Home Assistant and/or the `Matter Server`) followed by a new `Commissioning`; existing `Fabric`s keep their value. PSMD neither logs nor exposes the code, because Matter has no attribute for it.
