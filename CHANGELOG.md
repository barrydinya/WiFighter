# Changelog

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

## 3.2.0 — 2026-12-25
* Implemented complete `wf_core.h`: device table (MAX_DEV=28), upsert, leftover detection (markLeft), NVS prefs (toggles, periods, allow-list), helpers (MAC format, board info, phase color), power/dim.
* Implemented complete `wf_ui.h`: Home dashboard (live/left/high/tot tiles, phase-colored progress bar, radio flags, last-left card, error/toast banners), full Menu (scan toggle, devices, alerts, allow, settings, dump, clear confirm, about, home) with live counts.
* Button navigation (A next/cycle/select, B next/back; long B → Home) wired in main loop.
* Device / alert lists prioritize left devices; basic detail and about screens.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready to flash on M5StickC Plus / Plus2. Field-usable on owned networks.

## Previous
See git history for earlier stubs and scan implementation.
