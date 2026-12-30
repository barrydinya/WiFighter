# Changelog

## 3.6.0 — 2026-12-30
* Implemented complete `wf_core.h`: full device table (MAX_DEV=28), upsert with allow-list filtering, leftover detection (markLeft with configurable window), NVS prefs for all settings and allow-list, power/dim handling, MAC helpers, phase labels/colors, OUI lookup, BLE helpers, serial dump, clear table.
* Home dashboard and full Menu now fully functional with live data from the core.
* Passive listen-only design preserved: no deauth, association, injection, or GATT connect.
* Project complete and ready for field use on owned networks / authorized testing. Flash with PlatformIO or Arduino IDE.

## 3.5.0 — 2026-12-28
* Complete Home dashboard with colored count tiles, phase bar, last-left with kind+name, radios, uptime.
* Full Menu with live counts, navigation to all screens.
* Selectable device/alert lists with A to open full Detail view.
* Detail view shows MAC, kind, status, RSSI, hits, name, tag; A adds to allow-list.
* Allow List with remove support.
* Settings with cycling values for period/window.
* Clear confirmation screen.
* Improved navigation and toasts.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready for field use on owned networks. Home + Menu fully coded and polished.

## 3.4.0 — 2026-12-27
* Restored and polished complete Home dashboard with colored count tiles (LIVE / LEFT / HIGH / TOT), phase-colored progress bar, last-left card with kind marker, uptime, radio flags.
* Full Menu with live counts on Devices / Alerts, navigation for Settings / Allow / About / Clear / Dump.
* Complete Settings screen (toggles + period / window / sleep, persisted via NVS).
* Basic Allow List and Detail stubs; lists prioritize left devices.
* Button navigation (A acts/selects, B cycles/next; long B → Home) fully wired.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready for field use on owned networks. Home + Menu complete.

## Previous
See git history for earlier stubs and scan implementation.
