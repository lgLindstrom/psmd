# Terminology – PSMD

English terms used in software, documentation and continued discussion. The
term is the name used in the firmware and in all documents; the Swedish column
holds the wording used in [`manual.md`](manual.md), which is written in Swedish
and owns the behavior.

The terminology is split in two. **Terms in the manual** are the user-visible
terms; they are derived from `manual.md` and the Swedish column is the wording
the manual uses. **Internal terms** are used in the specification and the
firmware but do not appear in the manual; they have no Swedish wording.

Status: `Confirmed` = established, `Proposed` = proposed term, `TBD` = to
investigate/decide. Open questions with source are in
[`questions.md`](questions.md), decided ones in [`decisions/`](decisions/README.md).

`Operation Mode LED0` and `Operation Mode LED1` are the two LEDs that show
`Operation Mode` and current activity. `Output State LED` (`LED2`) mirrors
`Output State`. The short forms `LED0` and `LED1` refer to the same LEDs.
`Operation Mode LED0` was added by
[`TBD-43`](decisions/TBD-43-led0-and-led1-mode-patterns.md); its pin is open
(`GAP-02`).

> **Owner:** terminology and approved terms.
> **Read when needed:** [`questions.md`](questions.md) for terminology
> questions. Search the tables instead of reading the whole file.

## Terms in the manual

### Operation Modes

| Term (EN) | Swedish (manual.md) | Definition | Status |
|---|---|---|---|
| **Operation Mode** | Driftläge | The overall state of the device: `LOCAL`, `PAIRING`, `OPERATIONAL`, `IDENTIFY`, `OTA`, `OTA-MU` or `FEL`. | Confirmed |
| **`LOCAL`** (Local Mode) | Lokalt läge | Default mode at the first `Power-up` and after a `Factory Reset`; no connection to Home Assistant. See `manual.md` §6.1. | Confirmed |
| **`PAIRING`** (Pairing Mode) | Parkopplingsläge | Mode where the device is available for Matter `Commissioning`. See `manual.md` §6.1. | Confirmed |
| **`OPERATIONAL`** (Operational Mode) | Anslutet läge | Mode after a successful Matter `Commissioning`; the device belongs to a `Fabric` and can be controlled from Home Assistant. See `manual.md` §6.1. | Confirmed |
| **`IDENTIFY`** | Identifiering | Transient mode while a Matter Identify request is active; both mode LEDs `Fast Blink` in phase. See `manual.md` §6.7. | Confirmed |
| **`OTA`** | OTA-uppdatering | Transient mode while a Matter OTA image is downloaded or applied (`TBD-41`); `Operation Mode LED0` `Slow Blink`, `Operation Mode LED1` `Fast Blink`. See `manual.md` §7.1. | Confirmed |
| **`OTA-MU`** | Mätdelsuppdatering | Transient mode while the measurement unit is updated (`TBD-42`); `Operation Mode LED0` `Fast Blink`, `Operation Mode LED1` `Slow Blink`. See `manual.md` §7.2. | Confirmed |
| **`FEL`** | Fel | Transient fault mode after a fault or failed update; `Inverted Fast Blink` for 10 s, then the previous mode. See `manual.md` §6.1. | Confirmed |

### Controls and Indicators

| Term (EN) | Swedish (manual.md) | Definition | Status |
|---|---|---|---|
| **Button** | Knapp | The device's only physical control. | Confirmed |
| **Short Press** | Kort tryck | Press ≤ 3 s. | Confirmed |
| **Long Press** | Långt tryck | Press > 3 s. | Confirmed |
| **Press Threshold** | Trycktröskel | 3 s – the boundary between `Short Press` and `Long Press`. | Confirmed |
| **`Operation Mode LED0`** | Lägeslysdiod 0 | Added LED for `Operation Mode`; together with `Operation Mode LED1` it shows `Operation Mode` and current activity (`TBD-43`). See `manual.md` §5.1. | Confirmed |
| **`Operation Mode LED1`** | Lägeslysdiod 1 | The existing LED for `Operation Mode`; together with `Operation Mode LED0` it shows `Operation Mode` and current activity. See `manual.md` §5.1. | Confirmed |
| **`Output State LED`** (`LED2`) | Utgångslysdiod | Mirrors `Output State`; unchanged by `TBD-43`. See `manual.md` §5.1. | Confirmed |
| **Slow Blink** | Långsamt blink | 1 s on / 1 s off (0.5 Hz). | Confirmed |
| **Fast Blink** | Snabbt blink | 0.25 s on / 0.25 s off (2 Hz). | Confirmed |
| **Inverted Fast Blink** | Inverterat snabbt blink | `Fast Blink` on `Operation Mode LED0` and `Operation Mode LED1` with a 180° phase shift: one is on when the other is off. Used for `FEL` (`TBD-43`). | Confirmed |
| **On** | Tänd | An LED that is on without blinking. | Confirmed |
| **Off** | Släckt | An LED that is not lit. | Confirmed |

### Output and Load

| Term (EN) | Swedish (manual.md) | Definition | Status |
|---|---|---|---|
| **Output** | Utgång | The mains outlet that the connected equipment is supplied from. | Confirmed |
| **Output State** | Utgångstillstånd | `ON` or `OFF` for the `Output`. | Confirmed |
| **Load** | Utrustning | The equipment connected to the `Output`. | Confirmed |
| **Toggle** | Växla | Change `Output State` between `ON` and `OFF`. | Confirmed |

### Connectivity

| Term (EN) | Swedish (manual.md) | Definition | Status |
|---|---|---|---|
| **Commissioning** | Idrifttagning / parkoppling | The Matter process by which the device is added to a `Fabric`. | Confirmed |
| **Manual Pairing Code** | Manuell kod | The 11-digit code on the device label, entered by hand when the QR code cannot be scanned. Per-unit and provisioned at production (`TBD-24`). | Confirmed |
| **QR Code** | QR-kod | The label's machine-readable form of the onboarding payload, built from the discriminator and passcode. Per-unit and provisioned at production (`TBD-24`). | Confirmed |
| **Label** (device label) | Etikett | The label affixed to the device that carries its `QR Code` and `Manual Pairing Code` (`TBD-24`). | Confirmed |
| **Pairing Timeout** | Parkopplingstimeout | Time limit that ends `PAIRING`: it returns to `OPERATIONAL` if a `Fabric` remains, otherwise `LOCAL`. 3 minutes per the manual; verification against the Matter specification is open (`TBD-C13`). | TBD |
| **Fabric** | Fabric | Matter domain that a device belongs to; created by e.g. Home Assistant. | Confirmed |
| **Matterjs Server** | Matter Server | The Matter controller's server: the image `ghcr.io/matter-js/matterjs-server`, run as the compose service `matter-server`. Home Assistant ships it as its `Matter Server` app, which is the name the manual and the Home Assistant paths use. | Confirmed |
| **Home Assistant (HA)** | Home Assistant | The system PSMD can be integrated with. | Confirmed |
| **Decommissioning** | Avregistrering | Removing the device from a `Fabric` and from Home Assistant. Removing the last `Fabric` sends the device to `PAIRING` and erases the Wi-Fi credentials (`TBD-C21`, `TBD-36`); removing another controller's `Fabric` is open (`TBD-35`). | Confirmed |

### Lifecycle and Persistence

| Term (EN) | Swedish (manual.md) | Definition | Status |
|---|---|---|---|
| **Power-up** | `Power-up` (spänningssättning) | When the device is supplied with power from the wall outlet. | Confirmed |
| **Power-loss Recovery** | Återstart efter strömavbrott | `Output State` is **always set to `OFF`** at `Power-up`, regardless of the previous state. | Confirmed |
| **Factory Reset** | Fabriksåterställning | Device-side reset with a `Long Press` in `PAIRING`: `Fabric`s, Wi-Fi credentials and settings are erased and the device restarts in `LOCAL`; the firmware version is unchanged (`TBD-C21`, `TBD-45`). | Confirmed |

### Measurement

The behavior is in `manual.md` §6.3.

| Term (EN) | Swedish (manual.md) | Definition | Status |
|---|---|---|---|
| **Measurement** | Mätning | Continuous collection of electrical quantities from the `Load` by the `MU`, independent of the non-transient `Operation Mode`s. | Confirmed |
| **Measured Value** | Mätvärde | A quantity produced by the `MU` and republished by `MC` as a Matter attribute. `MC` never measures or derives one. | Confirmed |
| **Instantaneous Value** | Momentanvärde | A measured value for the current sample: voltage, current, apparent/active/reactive power, phase delay and frequency. | Confirmed |
| **Accumulated Value** | Ackumulerat värde | A measured value summed over time. Energy is the only accumulated value. | Confirmed |
| **Voltage** | Spänning | Measured voltage across the `Load` (V). | Proposed |
| **Current** | Ström | Measured current through the `Load` (A). | Proposed |
| **Apparent Power** | Skenbar effekt | Voltage times current (VA). | Proposed |
| **Active Power** | Aktiv effekt | Measured active power (W). | Proposed |
| **Reactive Power** | Reaktiv effekt | Power that oscillates between source and `Load` (var). | Proposed |
| **Phase Delay** | Fasförskjutning | Phase shift between voltage and current. Reported as `PowerFactor` in percent100ths (`TBD-C10`, `TBD-C19`). | Proposed |
| **Frequency** | Frekvens | Mains frequency (Hz). | Proposed |
| **Energy** | Energiförbrukning | Accumulated consumption over time, owned by the `MU`. It continues across `MC` power-up and across `MU` power loss (`TBD-12`). Reset from Home Assistant is open (`TBD-38`). Reported in mWh. | Proposed |

### Documentation

| Term (EN) | Swedish (manual.md) | Definition | Status |
|---|---|---|---|
| **Target Audience** | Målgrupp | The readers the manual addresses: end users, installers and administrators. | Confirmed |

## Internal terms

Used in the specification and the firmware; not in the manual, so no Swedish
wording.

### Functional units

| Term (EN) | Definition | Status |
|---|---|---|
| **Matter Controller** | Functional unit that handles the interface to Home Assistant through the Matter protocol. | Confirmed |
| **MC** | Abbreviation for `Matter Controller`. | Confirmed |
| **Measurement Unit** | Functional unit that performs the measurement and produces the measured values. It measures continuously, independent of the non-transient `Operation Mode`s. | Confirmed |
| **MU** | Abbreviation for `Measurement Unit`. | Confirmed |
| **Power Unit** | Functional unit that is the interface to the input and output signals. | Confirmed |
| **PU** | Abbreviation for `Power Unit`. | Confirmed |
| **I2C** | Communication channel between `MC` and `MU` (together with direct signals). | Confirmed |

### Modeling and protocol

| Term (EN) | Definition | Status |
|---|---|---|
| **Transition** | Change of `Operation Mode`, e.g. `LOCAL → PAIRING`. | Proposed |
| **Relay** | The physical component that closes/opens the `Output`. Internal: it is not used in [`manual.md`](manual.md), which says `Output` (`TBD-16`). | Confirmed |
| **Boot Mode** | The `Operation Mode` the device starts in at `Power-up`: `LOCAL` the first time, otherwise `OPERATIONAL` if the device was previously connected. | Confirmed |
| **Persisted State** | State that is stored in non-volatile memory and restored at `Power-up`. | Confirmed |
| **Pairing Window** | Period during `PAIRING` when `Commissioning` is allowed. Closed by `Pairing Timeout`, a successful `Commissioning`, or a `Long Press` (`Factory Reset`). | Proposed |
| **Commissioning Timeout** | Time limit for the `Commissioning` process itself. To be verified against the Matter specification. | TBD |
| **Fallback** | Automatic change out of `PAIRING` when it fails or `Pairing Timeout` expires: to `OPERATIONAL` if a `Fabric` remains, otherwise `LOCAL`. | Proposed |
| **Reconnect** | The device's attempt to resume contact with its `Fabric` after a restart. Behavior TBD per the Matter specification. | TBD |
| **Wi-Fi Provisioning** | How PSMD gets its Wi-Fi credentials: follows the method prescribed by Matter and Home Assistant. Exact flow TBD. | TBD |
| **Power Factor** | The ratio between active and apparent power. Not measured; `phase_delay` is reported as `PowerFactor` (`TBD-C10`, `TBD-C19`). | Confirmed |
| **Measurement Interval** | How often values are updated: 5 s, one value at a time to Home Assistant. | Confirmed |
| **Development Board** | The ESP32-C6 board the firmware is brought up on: button GPIO3 (active low), `Operation Mode LED1` GPIO2 (active high), `Output State` GPIO1 (active high) with the `Output State LED` on the same line (`TBD-C20`). | Confirmed |
| **Production Board** | PSMD's own board. Its pin map and electrical design are open (`GAP-02`, [`hardware.md`](hardware.md)). | Proposed |
| **Board Variant** | The board a build is made for, chosen with `CONFIG_PSMD_BOARD`. | Confirmed |

## Avoid ambiguous words

| Avoid | Use instead | Why |
|---|---|---|
| "status" on its own | `Output State`, `Operation Mode` or `Connection Status` | "Status" can mean several different things. |
| "mode" on its own | `Operation Mode` plus the value (`LOCAL`/`PAIRING`/`OPERATIONAL`/`IDENTIFY`/`OTA`/`OTA-MU`/`FEL`) | Makes clear which kind of mode is meant. |
| "on/off" in technical text | `ON`/`OFF` for `Output State`, `On`/`Off` for LEDs | Keeps the output state and the LED state apart. |
| "lamp" | `Operation Mode LED0` / `Operation Mode LED1` / `Output State LED` | Descriptive names; `LED0`/`LED1`/`LED2` are the short forms. |
