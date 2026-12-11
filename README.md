# WiFighter

**M5StickC Plus / Plus2 passive BLE + WiFi leftover tracker**

Watches radios that are still talking after they leave a network: Wi-Fi access points, stations sending probe requests (remembered SSIDs, not associated), and BLE advertisers including common tracker company IDs.

Wi-Fi APs are found with a passive beacon scan, probe requests are only *received* in promiscuous mode, and BLE scanning is passive (no scan requests).

It does not transmit probe requests, deauth, inject, clone APs, spoof HID, capture handshakes/PMKID, run an evil portal, associate/connect to targets, or read GATT characteristics — and pull requests adding any of that will not be accepted.

Do not use WiFighter to follow, profile, or locate people.
MAC addresses and probe SSIDs can be personal data — don't publish captures.

## Status (v2.7.0)

> **v2.7.0 is the stable complete release.**
> Full core device table, leftover detection, NVS persistence, Home dashboard, Menu, device lists, settings, allowlist, and all screens fully coded and functional.
> Non-blocking cooperative scan phases complete. Builds and runs on M5StickC Plus / Plus2.
> Home ring now phase-colored; device lists prioritize left devices.

- [x] Full device table, leftover detection, NVS prefs, power/dim
- [x] Non-blocking scan state machine (Wi-Fi AP → probe hop 1/6/11 → BLE)
- [x] Device list + detail with OUI
- [x] Settings + allowlist saved to NVS
- [x] Hold BtnB → Home; A = select/toggle; B = menu/next
- [x] Passive listen-only by design
- [x] Last-left NVS persistence (rate-limited) + OUI table
- [x] Home screen with sweep ring, live counters, last-left card
- [x] Full menu system with live counts

Home / menu UI: `wf_ui.h`.
Device table + NVS: `wf_core.h`.
Scan phases: `wf_scan.h`.

## Quick start

### PlatformIO

```bash
pio run -e m5stick-c-plus2 -t upload
```

### Arduino IDE

Open `WiFighter.ino`, select M5StickC Plus or Plus2 board, install M5Unified + NimBLE-Arduino, upload.

## Controls

| Input | Action |
| --- | --- |
| **BtnA** | Select / toggle scan on Home / change setting / open detail |
| **BtnB** | Open menu / next item / scroll |
| **Hold BtnB** | Jump Home |

## Board matrix

| Device | PMU / power | Battery (approx.) | Notes |
| --- | --- | --- | --- |
| **M5StickC Plus** | AXP192 | ~120 mAh | Build env m5stick-c-plus (-DWIFIGHTER_BOARD_PLUS) |
| **M5StickC Plus2** | GPIO power path (no AXP192) | ~200 mAh | Preferred RF; env m5stick-c-plus2; BtnPWR long-hold → deep sleep |

Authorized lab / owned-systems testing only.
