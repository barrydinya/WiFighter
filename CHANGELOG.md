# Changelog

## 3.2.0 — 2026-12-23
* Implemented complete `wf_core.h`: device table (MAX_DEV=28), upsert, leftover detection (markLeft), NVS prefs (toggles, periods, allow-list), helpers (OUI, MAC format, board info), power/dim stub.
* Implemented complete `wf_ui.h`: Home dashboard (live/left/high/tot tiles, phase-colored progress, radio flags, last-left, error/toast banners), full Menu (scan, devices, alerts, allow, settings, clear confirm, about, home) with live counts.
* Button navigation (A next/cycle, B select/back; long B → Home) wired in main loop.
* Device / alert lists prioritize left devices; detail view with OUI; settings live-cycle values.
* Still fully passive / listen-only by design. No deauth, association, injection, or GATT connect.
* Ready to flash on M5StickC Plus / Plus2. Field-usable on owned networks.

## Previous
See git history for earlier stubs and scan implementation.
