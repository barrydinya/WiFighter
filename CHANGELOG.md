# Changelog

## 3.8.0 — 2026-12-31
* Persisted last-left device MAC to NVS so it survives reboots (restore on boot, save on new left).
* Improved Home sweep ring: dual outline, denser steps, center dot for clearer phase indication.
* Home and Menu remain fully coded, responsive, and live-updating.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready for field use on owned networks / authorized testing.

## 3.7.0 — 2026-12-30
* Polished Home dashboard: added phase-colored sweep ring indicator alongside progress bar for better scan phase visibility.
* Device and Alert lists now prioritize left devices first (most recent leftovers at top), then live devices, with proper index mapping and paging support.
* Added control footer hints on Menu, Settings, and list screens for clearer navigation.
* Improved list handling for variable length (left-priority ordering).
* Home + Menu fully coded, polished, and responsive. Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready for field use on owned networks / authorized testing.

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

## Previous
See git history for earlier stubs and scan implementation.
