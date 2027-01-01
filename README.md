# WiFighter

**Passive BLE + WiFi leftover tracker for M5StickC Plus / Plus2.**

Detects nearby WiFi APs, probe requests, and BLE advertisers, then marks devices that leave (no longer seen within a configurable window). Designed for authorized security research, lab monitoring of your own networks/devices, and educational demos.

**Authorized use only.** Observe only networks and devices you own or have explicit written permission to monitor. No deauth, injection, handshake capture, evil portal, GATT connection, or active attacks are implemented.

## Features

- Passive WiFi AP scan (beacon listen)
- Passive probe-request sniffing (channel hop on 1/6/11)
- Passive BLE advertisement scan (NimBLE)
- Device table with MAC, SSID/name, RSSI, hits, kind (W/P/B), high-interest tag
- Leftover detection (configurable window)
- Allow-list (ignore specific MACs, persisted in NVS)
- On-device UI: Home dashboard with colored count tiles + phase-colored progress + sweep ring, full Menu, Devices list, Alerts, Allow list, Settings, Detail view, About
- Button navigation (A select/act, B next/cycle; long B → Home)
- Settings: toggles, scan period, left window, idle dim, brightness
- Serial dump of device table
- OUI vendor hints
- Battery level on header
- PlatformIO + Arduino IDE compatible
- Supports M5StickC Plus and Plus2

## Hardware

- M5StickC Plus or M5StickC Plus2
- USB-C cable for power/flash/serial

## Build & Flash

### PlatformIO (recommended)

1. Install [PlatformIO](https://platformio.org/).
2. Clone the repo.
3. `pio run -e m5stick-c-plus` or `pio run -e m5stick-c-plus2`
4. `pio run -t upload`
5. `pio device monitor`

Board JSON files are included in `boards/`.

### Arduino IDE

1. Add M5Stack board manager URL and install M5StickC Plus / Plus2 support.
2. Install libraries: M5Unified, NimBLE-Arduino.
3. Open `WiFighter.ino` and flash.

## Controls

- **Home**: A → toggle scan, B → force next scan cycle
- **Menu / lists / settings**: A → select / action, B → next item
- **Long hold B**: always return to Home (from any screen)
- First press while dimmed only wakes the display

## Screens

- **Home**: colored LIVE / LEFT / HIGH / TOT tiles, phase-colored progress bar + sweep ring, next scan countdown, last left device (kind + name), radio status, error/toast banners, uptime
- **Menu**: all actions with live counts + footer hints
- **Devices / Alerts**: scrollable list prioritizing left devices (kind, short MAC, RSSI, name); A → detail
- **Allow List**: managed MACs that are ignored; A removes selected
- **Settings**: toggles and values (A cycles/changes, B next)
- **Detail**: full info + vendor; A adds to allow-list
- **About**: version, board, legal note

## Legal / Ethical

This tool is for **authorized penetration testing, security research, and educational purposes** on systems you own or have explicit written permission to monitor. Unauthorized access, interception, or disruption of networks/systems is illegal. Respect scope. No active attacks are present by design.

## Status

v3.8.0 — Complete core, polished Home dashboard (colored tiles + improved sweep ring), full Menu/Settings/Detail/Allow with left-priority lists, last-left NVS persistence. Passive listen-only. Ready for field use on owned networks.

## License

MIT (see LICENSE)
