# Changelog

## 3.2.0 — 2026-12-25
* Implemented complete `wf_core.h`: device table (MAX_DEV=28), upsert, leftover detection (markLeft), NVS prefs (toggles, periods, allow-list), helpers (MAC format, board info, phase color), power/dim.
* Implemented complete `wf_ui.h`: Home dashboard (live/left/high/tot tiles, phase-colored progress bar, radio flags, last-left card, error/toast banners), full Menu (scan toggle, devices, alerts, allow, settings, dump, clear confirm, about, home) with live counts.
* Button navigation (A next/cycle/select, B next/back; long B → Home) wired in main loop.
* Device / alert lists prioritize left devices; basic detail and about screens.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready to flash on M5StickC Plus / Plus2. Field-usable on owned networks.

## Previous
See git history for earlier stubs and scan implementation.
