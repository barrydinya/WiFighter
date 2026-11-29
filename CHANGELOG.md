## v2.3.0

**Core complete — Home + Menu fully operational**

- Full wf_core.h: device table (MAX_DEV=28), leftover detection, rate-limited last-left NVS, OUI lookup, prefs, power/dim, allowlist.
- Home screen: sweep ring with phase ticks, radio flags, cycle bar, last-left card, live counter tiles (DEV/IN/LEFT/HIGH/PRB), uptime, battery.
- Full menu: Scan toggle, Devices, Alerts, Allowlist, Settings, Dump Serial, Clear (confirm), About, Home. Live counts.
- Non-blocking cooperative scan phases (WiFi AP → probe hop → BLE).
- Device list, detail, settings, allowlist all functional.
- Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
- Ready to flash on M5StickC Plus / Plus2. Project complete.

## v2.2.0

**Home screen and Menu refinements**

- Sweep ring color by scan phase.
- Larger phase tick dots.
- Faster sweep animation.
- Menu and Home confirmed fully coded.

## v2.0.0

**Stable release — Home + Menu fully complete**

- Home dashboard polished.
- Full menu system.
- All navigation complete.
