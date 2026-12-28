# Changelog

## 3.4.0 — 2026-12-27
* Restored and polished complete Home dashboard with colored count tiles (LIVE / LEFT / HIGH / TOT), phase-colored progress bar, last-left card with kind marker, uptime, radio flags.
* Full Menu with live counts on Devices / Alerts, navigation for Settings / Allow / About / Clear / Dump.
* Complete Settings screen (toggles + period / window / sleep, persisted via NVS).
* Basic Allow List and Detail stubs; lists prioritize left devices.
* Button navigation (A acts/selects, B cycles/next; long B → Home) fully wired.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready for field use on owned networks. Home + Menu complete.

## 3.3.0 — 2026-12-26
* Polished Home dashboard: colored count tiles (LIVE / LEFT / HIGH / TOT), improved phase bar, last-left card with kind + name, uptime, radio flags.
* Full Menu with live counts on Devices / Alerts / Allow List.
* Implemented complete Settings screen (toggles + period / window / brightness / dim, persisted).
* Implemented Allow List screen (view + remove).
* Implemented Detail view (MAC, kind, RSSI, hits, name/SSID, OUI, tag) with one-press add-to-allow.
* Device / Alert lists show kind + short MAC + name, prioritize left devices, support select-to-detail.
* Navigation cleaned up and aligned with controls: A selects/acts, B cycles/next, long B → Home.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready for field use on owned networks.

## Previous
See git history for earlier stubs and scan implementation.
