# ESPectro

<p align="center">
  <a href="README.md">🇬🇧 English</a> · <a href="README.es.md">🇪🇸 Español</a>
</p>

<p align="center">
  <img src="docs/branding/logo-banner.jpg" width="480" alt="ESPectro logo">
</p>

<p align="center">
  <img src="https://img.shields.io/badge/status-WIP-orange" alt="Status: Work in Progress">
  <img src="https://img.shields.io/badge/platform-ESP32-blue" alt="Platform: ESP32">
  <img src="https://img.shields.io/badge/firmware-ESP--HACK-critical" alt="Firmware: ESP-HACK">
  <img src="https://img.shields.io/badge/version-v1.3-blue" alt="Firmware version: v1.3">
  <img src="https://img.shields.io/github/license/lank-one/ESPectro" alt="License">
  <img src="https://img.shields.io/badge/sponsor-%E2%9D%A4-ff69b4?logo=githubsponsors" alt="Sponsor">
</p>

🚧 **Work in progress** — hardware and documentation are still being built.

A DIY multi-function pentesting device built on the [ESP-HACK](https://github.com/Teapot174/ESP-HACK) firmware.

> 💛 **Support ESPectro** — this project (hardware, firmware and docs) is funded through [GitHub Sponsors](https://github.com/sponsors/lank-one), not sold as a finished product (see [Legal Disclaimer](#legal-disclaimer) for why). Sponsorships fund PCB runs, components and ongoing documentation — [become a sponsor →](https://github.com/sponsors/lank-one)

## Table of Contents

- [Project Status](#project-status)
- [Bill of Materials](#bill-of-materials)
- [Wiring Guide](#wiring-guide)
- [Known Issues & Design Decisions](#known-issues--design-decisions)
- [MCP — Natural-Language Control](#mcp--natural-language-control-local-first)
- [Firmware Installation](#firmware-installation)
- [Legal Disclaimer](#legal-disclaimer)
- [Credits](#credits)

## Project Status

**ESPectro-0** (prototype) — functional, pending enclosure:

- [x] Components selected and ordered (BOM)
- [x] Assembled on the ESP-HACK reference PCB (left flat / un-snapped)
- [x] Firmware built and flashed (ESPectro fork, SH1106 environment)
- [x] All modules wired and tested: OLED, Wi-Fi, BT, microSD, CC1101 (SubGHz), IR TX/RX
- [x] Wiring and pinouts documented ([Assembly Notes](docs/ASSEMBLY-NOTES.md))
- [x] **Hunt — passive BLE recon:** scanner, Fox Hunt (RSSI tracking) and multi-brand tracker detection (AirTag, Tile, SmartTag, Google FMD, Chipolo, Pebblebee, DULT…)
- [ ] Enclosure / 3D case
- [ ] Final photos of the assembled device

**ESPectro-1** (first compact, stacked unit) — main board working:

- [x] V-score snapped; main board and back plate separated
- [x] Buttons, pre-tested microSD module, CC1101 socket and ESP32 soldered directly
- [x] Firmware flashed; OLED, buttons, microSD and SubGHz tested live
- [x] Battery (BAT) wires soldered and checked
- [ ] OLED soldered (after Kapton insulation)
- [ ] IR emitter / receiver (bare components)
- [ ] Back plate: AP2112K regulator, power switch, TP4056 charger, battery connector
- [ ] Stack with standoffs + LiPo battery
- [ ] Compact enclosure (parametric OpenSCAD)

**ESPectro-2 / 3 / 4** — pending (one board is waiting for a faulty microSD module to be replaced).

## Bill of Materials

Components for **one** compact, battery-powered **ESPectro** (ESPectro-1 onwards), with purchase links.
_(Approximate prices, VAT included; shipping and soldering tools not included. "—" = price still to be added.)_

### Main board

| Qty | Component | Purchase | Approx. unit price |
| --- | --- | --- | --- |
| 1 | Custom PCB — official ESP-HACK reference design | [JLCPCB](https://jlcpcb.com/) | €4.31 |
| 1 | ESP32 Dev Kit, **38-pin, wide (~28 mm)**, WROOM-32, USB-C, CP2102 — Diymore, 1 of a 3-pack (€10.99 single) | [Amazon.es](https://www.amazon.es/dp/B0D9BSKR16) | ≈€6.66 |
| 1 | CC1101 433 MHz RF module — ICQUANZX | [Amazon.es](https://www.amazon.es/dp/B07YX92NMP) | €8.99 |
| 1 | 1.3" OLED display (SH1106, I²C) — ½ of a 2-pack | [Amazon.es](https://www.amazon.es/dp/B0DFCKSWH9) | ≈€6.00 |
| 4 | Tactile buttons 6×6 mm, **2-pin SMD** — 4 of a 20-pack | [AliExpress](https://es.aliexpress.com/item/4000678658427.html) | ≈€0.44 |
| 1 | MicroSD module **3.3V** (mini, pinout `3V3·CS·MOSI·CLK·MISO·GND`) — Create idea, 1 of a 10-pack | [Amazon.es](https://www.amazon.es/dp/B0DRXBF5RW) | ≈€1.40 |
| 1 + 1 | IR receiver **VS1838B** + IR LED **940 nm 5 mm** (bare components) — 1 pair of an EMSea 20+20 kit | [Amazon.es](https://www.amazon.es/dp/B0CN8KPVQM) | ≈€0.64 |
| 1 | Resistor 100–220 Ω, ¼ W (in series with the IR LED) — from an assortment kit (€11.99 the kit) | [Amazon.es](https://www.amazon.es/dp/B09LRWR4D2) | a few cents |
| 2 × 4 pins | 2.54 mm **female** header (socket for the CC1101) | [Amazon.es](https://www.amazon.es/ANGEEK-Single-Breakable-Connector-Arduino/dp/B07XXXNH9V) | ≈€0.48 |

### Back plate (power)

| Qty | Component | Purchase | Approx. unit price |
| --- | --- | --- | --- |
| 1 | TP4056 charger module, USB-C, **with protection** (OUT± / B± pads) — StarMaker, 1 of a 5-pack | [Amazon.es](https://www.amazon.es/dp/B0D9TSG6VB) | ≈€1.40 |
| 1 | AP2112K-3.3TRG1 LDO regulator, SOT-23-5 — MSKSEMI, the exact part in the reference PCB design (LCSC C22365427) | [LCSC](https://www.lcsc.com/product-detail/C22365427.html) | ≈€0.08 _(+ shipping/import fees from LCSC)_ |
| 1 | Mini slide switch SPDT, 3 pins (on the POWER pads, or wired to the case wall) — 1 of a VEXUNGA 80-piece kit (8 types) | [Amazon.es](https://www.amazon.es/dp/B0FG2TSLFC) | ≈€0.13 |
| 1 | LiPo 1S battery **EEMB LP603449**, 3.7 V 1100 mAh, built-in PCM, JST-PH 2.0 plug — ¼ of a 4-pack | [Amazon.es](https://www.amazon.es/s?k=EEMB+LP603449) | ≈€6.50 |
| 1 | JST-PH 2.0 2-pin **male** cable, 10 cm, 22 AWG — 1 of a 40+40 pack | [Amazon.es](https://www.amazon.es/dp/B0G5Y61VP3) | ≈€0.21 |
| 4 + 8 | 15 mm spacers **3D-printed in PETG** (design coming) + M2×4 countersunk screws | — | — |

**Approx. cost per unit: ≈ €37.24** _(main board ≈ €28.92 + power ≈ €8.32; excludes shipping/import fees, the printed spacers, consumables and tools)._

### Consumables (shared across units)

Kapton tape 10 mm · 1 mm double-sided foam tape (OLED support) · thin double-sided PET tape (3M 9088, to fix the battery) · 0.8 mm lead-free solder with flux core · isopropyl alcohol 99 % (flux cleaning).

> ⚠️ **MicroSD module note:** this board needs the **3.3 V mini** module with pin order `3V3 · CS · MOSI · CLK · MISO · GND` (VCC and GND at opposite ends). The common large "Micro SD Card Adapter" (order `CS·SCK·MOSI·MISO·VCC·GND`, with a 5 V level-shifter) does **not** fit this footprint. **Test every module before soldering it** — see the [Assembly Notes](docs/ASSEMBLY-NOTES.md).

> ⚠️ **ESP32 note:** only the **wide** 38-pin DevKit fits (pin rows ~25 mm apart). The "narrow" 38-pin boards (~25.5 mm wide, rows ~22.5 mm apart) do **not** fit.

> ⚠️ **Battery note:** the battery must be ≤ ~35 mm wide and ≈ 6 mm thick to fit behind the back plate. Check the **model number** on the datasheet, not just the title (a listing titled "503449" was actually a 6.3 mm-thick **603449**). JST-PH battery polarity is not standardised — **measure it** (red = +) before connecting.

<details>
<summary>ESPectro-0 (prototype) differences</summary>

ESPectro-0 used an AZDelivery ESP32 Dev Kit ([B0DHY22H5B](https://www.amazon.es/dp/B0DHY22H5B), €15.04, no longer available), IR emitter/receiver **modules** ([Bricogeek](https://tienda.bricogeek.com/sensores-luz-infrarrojos/2122-kit-emisor-y-receptor-ir-38khz-940nm.html), €2.80) and no battery (powered over USB-C). Approx. cost: ≈ €39.46.
</details>

## Wiring Guide

Full pinouts, wiring details and lessons learned from the ESPectro-0
prototype build are documented here:

📄 [Assembly Notes (EN)](docs/ASSEMBLY-NOTES.md) · [Notas de montaje (ES)](docs/ASSEMBLY-NOTES.es.md)

### OLED Display (SH1106, I²C) — ✅ Soldered & verified

| Display Pin | ESP32 GPIO |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SDA | G21 |
| SCL | G22 |

### Navigation Buttons — ✅ Soldered & verified

Each button connects one leg to the listed GPIO, the other to GND (firmware uses internal pull-ups).

| Function | ESP32 GPIO |
|---|---|
| UP | G27 |
| DOWN | G26 |
| OK | G33 |
| BACK | G32 |

### CC1101 433MHz Module (SPI) — ✅ Soldered & verified

| CC1101 Pin | ESP32 GPIO |
|---|---|
| VCC | 3V3 |
| GND | GND |
| SCK | G18 |
| MOSI | G23 |
| MISO | G19 |
| CSN (CS) | G5 |
| GDO0 | G4 |

### microSD Module (dedicated SPI bus) — ✅ Soldered & verified

| SD Module Pin | ESP32 GPIO |
|---|---|
| VCC | 3V3 |
| GND | GND |
| CS | G15 |
| MOSI | G13 |
| SCK (CLK) | G14 |
| MISO | G17 |

> The SD card runs on its own dedicated SPI instance in firmware (`sdSPI`), separate from the CC1101's hardware SPI bus above — the two do not share pins.

### Infrared Emitter / Receiver — ✅ Soldered & verified

| Signal | ESP32 GPIO |
|---|---|
| IR TX (emitter) | G16 |
| IR RX (receiver) | G35 |

## Known Issues & Design Decisions

**Breadboard prototyping — discontinued.** Early prototyping used two 830-point breadboards with Female-Female DuPont jumpers wired directly into the ESP32 header. This was abandoned after repeated contact/connection failures on the header pins — the friction-fit sockets degraded quickly under normal handling, making the board unreliable beyond short bench tests.

**Resolved: official reference PCB instead of a custom design or perfboard.** Rather than designing a PCB from scratch or moving to perfboard and hand soldering, this build uses the **official ESP-HACK reference PCB**, whose Gerber files are published by the firmware author in the upstream repository's `/others` folder (design credited to **Teapot174** and **Dripside**). Reusing the vetted reference design:

- guarantees the physical pinout matches the firmware's hardcoded GPIO map (`src/CONFIG.h`) exactly, with no risk of a wiring-to-firmware mismatch,
- skips PCB design and review time entirely,
- benefits from prior community use of that same layout.

Boards were ordered through **JLCPCB**, with an estimated delivery of **7–10 business days**.

> **Note on reuse:** the Gerber files are not this repository's own design — they belong to the upstream ESP-HACK project. If you mirror them into your own repo rather than only linking to the source, keep the original attribution intact and check the upstream repository's license before redistributing.

📄 **Full build notes:** [Assembly Notes (EN)](docs/ASSEMBLY-NOTES.md) · [Notas de montaje (ES)](docs/ASSEMBLY-NOTES.es.md)

## Hunt — BLE Reconnaissance

A top-level menu section (fox icon) that turns ESPectro into a **passive** Bluetooth LE recon tool:

- **BLE Scanner** — lists nearby BLE devices by signal, with company ID, service UUIDs and an auto-classification tag.
- **Fox Hunt** — pick a device and track it down by RSSI (big readout, proximity bar, HOT/COLD trend).
- **Tracker detection** — flags AirTag/Find My, Tile, Samsung SmartTag, Google Find My Device, Chipolo, Pebblebee, the generic DULT anti-stalking standard, Flipper Zero and Flock Safety cameras.

> **⚠️ Listen-only.** Hunt never transmits; detection tags are hints, not proof (BLE advertisements are unauthenticated). For defensive anti-stalking sweeps and learning, not for tracking people.

📄 Full details: [docs/BLE-HUNT.md](docs/BLE-HUNT.md)

## MCP — Natural-Language Control (local-first)

The firmware exposes a small JSON command API (one shared dispatcher over
**USB** today; Wi-Fi / SoftAP planned) so an AI assistant can drive the device
in plain language — fully self-hosted, no cloud required. Current capabilities:

- `ping` — device / firmware check
- `ble_scan`, `ble_track` — the Hunt scanner and Fox Hunt, exposed to the AI
- `wifi_scan` — nearby 2.4 GHz networks (SSID, BSSID, RSSI, channel, encryption)
- `ir_list`, `ir_send`, `ir_read`, `ir_tvbgone` — infrared from the SD card
  **(beta — not yet field-tested)**

The companion MCP server and its setup guide ship in a later release. Everything
above is **reconnaissance-focused and passive**, bound by the
[Legal Disclaimer](#legal-disclaimer) below.

## Firmware Installation

The ESPectro firmware lives in this repo under [`firmware/`](firmware/). It is a
fork of [ESP-HACK](https://github.com/Teapot174/ESP-HACK) by **Teapot174** —
see [`firmware/NOTICE.md`](firmware/NOTICE.md) for attribution and changes.

### Prerequisites

- [VS Code](https://code.visualstudio.com/) with the **PlatformIO** extension
  (or PlatformIO Core / `pio` CLI)
- A **USB-C data cable** (not charge-only)
- A USB-to-UART driver if your board needs it (CP2102 or CH340)

### Steps

1. Clone this repository and enter the firmware folder:
   ```bash
   git clone https://github.com/lank-one/ESPectro.git
   cd ESPectro/firmware
   ```
2. Open the `firmware/` folder in **VS Code** (PlatformIO auto-detects it).
3. Connect the ESP32 via USB-C and confirm it's detected:
   ```bash
   pio device list
   ```
4. Build and flash using the **SH1106** environment:
   ```bash
   pio run -e SH1106 --target upload
   ```
   (In the PlatformIO toolbar you can also just press **Upload** — it compiles
   and flashes in one step.)
5. *(Optional)* Open the serial monitor: `pio device monitor`
6. *(Optional)* Prepare the microSD — see the
   [Assembly Notes](docs/ASSEMBLY-NOTES.md) and the
   [firmware README](firmware/README.md).

> If flashing fails with *"chip stopped responding"*, retry, use a good data
> cable on a direct USB port, and add `upload_speed = 115200` to
> `platformio.ini`.

## Legal Disclaimer

This project is a hardware build guide for a device running the third-party, open-source **ESP-HACK** firmware. It is published strictly for educational and authorized security-research purposes.

By building and/or using this device, you agree to the following, which mirrors the upstream project's own disclaimer:

> "This firmware is designed exclusively for research purposes and hardware testing. By using the firmware, you must comply with the laws of your region. The firmware creator is not responsible for your actions."

In addition:

- **You are solely responsible for how you use this device.** Only use it against systems, networks, and RF devices you own or have explicit, written authorization to test.
- **Jamming is illegal in most jurisdictions and is explicitly called out as such by the upstream firmware author.** Any Sub-GHz or NRF24 functionality in ESP-HACK that constitutes RF jamming is present in the firmware for research/lab documentation purposes only and **must not** be used to disrupt licensed radio services, emergency communications, or any third-party equipment.
- **Wi-Fi and Bluetooth disruptive features** (deauthentication, beacon spam, BLE spam, evil portal, etc.) can violate telecommunications and computer-misuse laws in many countries even on networks you believe are "abandoned" or "public." Confirm you have authorization before use.
- **RFID/iButton/NFC emulation and cloning features** may be regulated depending on your jurisdiction and the credential type. Do not clone or emulate access credentials you are not authorized to possess or test.
- The author of this repository (the hardware build documentation) is **not the developer of ESP-HACK** and assumes no liability for how the firmware or the assembled device is used by third parties.
- This project is released for research and educational purposes only. **The author accepts no responsibility for misuse, damages, or legal consequences arising from the construction or operation of this device.**

If you are unsure whether a specific use case is legal in your country, consult local telecommunications and computer-misuse regulations, or a qualified legal professional, before proceeding.

## Credits

- **Firmware:** [ESP-HACK](https://github.com/Teapot174/ESP-HACK) by Teapot174, licensed under AGPL-3.0
- **Reference PCB design:** Teapot174 and Dripside — Gerber files published in the upstream repository's `/others` folder
- **Hardware build, wiring documentation, and this repository:** [lank-one](https://github.com/lank-one)

## Sponsors

See who's currently sponsoring ESPectro on the [GitHub Sponsors page →](https://github.com/sponsors/lank-one)

## License

This repository contains two separately licensed parts:

- **Documentation, hardware notes and branding** (everything outside
  `firmware/`): licensed under the **MIT License** — see [`LICENSE`](LICENSE).
- **Firmware** (the `firmware/` folder): licensed under the
  **GNU Affero General Public License v3.0 (AGPL-3.0)** — see
  [`firmware/LICENSE`](firmware/LICENSE). It is a fork of
  [ESP-HACK](https://github.com/Teapot174/ESP-HACK) by **Teapot174** and
  inherits its license. See [`firmware/NOTICE.md`](firmware/NOTICE.md) for
  attribution and the list of changes.
