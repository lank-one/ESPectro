# Hunt — BLE Reconnaissance & Tracker Detection

> **⚠️ Listen-only.** The Hunt tools are **100% passive**: they only *receive* BLE advertisements. ESPectro never transmits while scanning or tracking. Detection tags are **hints, not proof** — BLE advertisements are not authenticated, so any device can imitate another. Use this for defensive sweeps (e.g. checking whether an unknown tracker is following you) and learning, not surveillance of others.

Hunt is a top-level menu section (fox icon) that turns ESPectro into a passive Bluetooth Low Energy recon tool. It has two modes built on one scan engine: a **BLE Scanner** and a **Fox Hunt** (physical RSSI tracking of a chosen device).

## Table of Contents
- [BLE Scanner](#ble-scanner)
- [Fox Hunt](#fox-hunt)
- [Tracker classification](#tracker-classification)
- [Limitations & ethics](#limitations--ethics)
- [Source files](#source-files)

## BLE Scanner

Scans continuously for nearby BLE devices and lists them, sorted by signal strength (RSSI). For each device it shows:

| Field | Meaning |
|---|---|
| Tag | Auto-classification of the device/tracker type (see table below), or blank if unknown |
| Name | Advertised device name, if any |
| MAC | Bluetooth address |
| RSSI | Signal strength in dBm (closer to 0 = physically closer) |

Up to 40 devices are kept in memory (LRU eviction when full). The scanner also reads each device's **manufacturer company ID** and advertised **service UUIDs**, which help identify an unnamed device by its vendor.

## Fox Hunt

Pick a device from the scanner list (OK) and ESPectro switches to a tracking screen to help you **physically locate it**:

- A large, smoothed **RSSI** readout.
- A **proximity bar** (−90…−40 dBm mapped to 0…100%).
- A **HOT / COLD** trend as you move — getting warmer or colder relative to a slow reference.
- **"SEARCHING"** when the target stops being seen.

Back returns to the list. This is the classic "fox hunting" (radio direction finding) technique applied to BLE.

## Tracker classification

The scanner tags known item-tracker and device families from their advertising data. Identifiers were cross-checked against [Kismet's Bluetooth tracker list](https://www.kismetwireless.net/docs/readme/datasources/bluetooth-trackers/) and [magikh0e/surveillance-signatures](https://github.com/magikh0e/surveillance-signatures).

| Tag | Family | Detected by |
|---|---|---|
| `FindMy` | Apple AirTag / Find My accessory (separated) | Manufacturer data `0x004C`, type byte `0x12` |
| `Apple` | Other Apple device | Manufacturer data `0x004C` |
| `Flipper` | Flipper Zero | Service UUID `0x3081`–`0x3083`, or name |
| `Tile` | Tile tracker | Service UUID/data `0xFEED` / `0xFEEC` |
| `SmartTag` | Samsung Galaxy SmartTag | Service `0xFD5A` |
| `GoogleFMD` | Google Find My Device network tag | Service data `0xFEAA`, frame byte `0x40`/`0x41` |
| `Chipolo` | Chipolo tracker | Service data `0xFE33` |
| `Pebblebee` | Pebblebee tracker | Service UUID `0xFA25` |
| `DULT` | Generic anti-stalking tracker (cross-industry spec) | Service data `0xFCB2` |
| `Flock` | Flock Safety ALPR camera | MAC OUI match |

> **⚠️ These are heuristics.** BLE advertisements are unauthenticated and some vendors reuse non-official identifiers, so a tag can be wrong in either direction (false positive or miss). Deliberately *excluded* to avoid false positives: the bare Samsung company ID (`0x0075`, which every Samsung phone broadcasts) and `0xFEAA` without the Google frame byte (that alone is an Eddystone beacon).

## Limitations & ethics

- **Passive only** — ESPectro does not transmit during Hunt. The firmware's disruptive/jamming features remain **disabled** by design (see the main README's legal disclaimer).
- **Privacy MACs** — modern trackers and phones rotate random addresses, which limits persistent tracking by MAC alone.
- Intended uses: anti-stalking self-checks, learning BLE, and authorized security research. Do not use it to track people without consent.

## Source files

- `firmware/src/ble_scan.cpp` / `ble_scan.h` — scan engine, device store, and the `classifyDevice()` tracker classifier.
- `firmware/src/main.cpp` — Hunt menu section and the `handleHuntSubmenu()` / tracking UI.
