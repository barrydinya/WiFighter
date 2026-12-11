## v2.7.0

**UI polish — Home ring phase colors + list prioritization**

- Home dashboard sweep ring now colors by active scan phase (green WiFi, amber probe, cyan BLE).
- Device and alert lists prioritize left devices (most recent first), then live devices.
- Faster ring animation for better visual feedback while scanning.
- Confirmed full Menu and Home screen complete and responsive on 240x135.
- Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
- Ready to flash on M5StickC Plus / Plus2. Released on GitHub.

## v2.6.0

**Final polish — project complete and released**

- Confirmed Home dashboard (sweep ring, live counters, last-left card, radio flags, cycle bar) and full Menu system are fully coded and responsive.
- Minor UX refinements: toast handling, layout consistency on 240x135, battery icon.
- Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
- Ready to flash on M5StickC Plus / Plus2. Released on GitHub.

## v2.5.0

**Core complete — full functional release**

- Implemented complete `wf_core.h`: device table (MAX_DEV=28), leftover detection with rate-limited last-left NVS, OUI lookup support, prefs, power/dim, allowlist, helpers.
- Home dashboard and Menu fully operational with live updates.
- Non-blocking cooperative scan phases (WiFi AP → probe hop → BLE) integrated.
- Device list, detail, settings, allowlist all functional.
- Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
- Ready to flash on M5StickC Plus / Plus2. Project complete.

## v2.4.0

**Home + Menu polish and UX improvements**

- Smoother Home dashboard: larger counter tiles, better phase color coding on sweep ring, clearer last-left card.
- Menu now shows live counts more reliably and has improved scrolling/selection highlight.
- Minor layout tweaks for 240x135 landscape to reduce overflow and improve readability.
- Battery icon and header refined.
- Still fully passive / listen-only. Project remains complete and ready for flash.

## v2.3.0

**Core complete — Home + Menu fully operational**

- Full wf_core.h: device table (MAX_DEV=28), leftover detection, rate-limited last-left NVS, OUI lookup, prefs, power/dim, allowlist.
- Home screen: sweep ring with phase ticks, radio flags, cycle bar, last-left card, live counter tiles (DEV/IN/LEFT/HIGH/PRB), uptime, battery.
- Full menu: Scan toggle, Devices, Alerts, Allowlist, Settings, Dump Serial, Clear (confirm), About, Home. Live counts.
- Non-blocking cooperative scan phases (WiFi AP → probe hop → BLE).
- Device list, detail, settings, allowlist all functional.
- Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
- Ready to flash on M5StickC Plus / Plus2. Project complete.
