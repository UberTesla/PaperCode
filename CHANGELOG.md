# Changelog

All notable changes to PaperCode are documented in this file.

## [0.4.0] - 2026-12-15
### Fixed
- Resolved `main.cpp` missing forward declaration for `syncSettingsFromStorage()`, `editor_controller.h` `ED_NONE` enum collision, and `display_wifi_picker.cpp` missing `wifi_picker_controller.h` include so `pio run` builds `firmware.bin` cleanly.
- Greyed out `< Prev` and `Next > (S3)` on the empty-queue screen and `Clear Queue` when the queue is empty.
- Added QR Version 10 payload length clamping (`QR_MAX_PAYLOAD_BYTES = 271`) in `BarcodeEngine::renderQRCode()`.
- Replaced silent camera failures on plain HTTP in the device Web UI with clear HTTPS/photo guidance.

### Added
- `APP_VERSION` (`fwVersion`) reported in device Settings, BLE/USB `state`/`settings_get`, and `/api/queue` + `/api/settings`.
- Direct **Wi-Fi List** button in Settings footer and two-tap **Forget** (`Del` → `Sure?`) in the on-device Wi-Fi Picker.
- On-device **Merge** and **Replace** backup restore buttons in Settings with dynamic `SD` / `FS` storage labels.
- Second symbol page (`KB_SYM2`) on the on-device touch keyboard (`$ ^ ; , ~ ' " \` \ [ ] { } | < >`).
- Offline-cached `@zxing/browser` (`docs/zxing-browser.min.js`) in the PWA (`docs/sw.js` `papercode-pwa-v7`), automatic scanned symbology format mapping (`qr` vs `code128`), 24 KB BLE/USB import size warning, and **Offline Draft Mode** (`localStorage` editing + push-to-device merge).
- BLE/USB `wifi_scan` and `wifi_portal_check` commands with matching UI controls in the PWA Wi-Fi dialog.
- Native core unit tests (`test/test_core/`) and GitHub Actions CI (`.github/workflows/build.yml`) enforcing the 1.5 MB M5Launcher `app0` limit.

## [0.3.0] - 2026-12-13
### Added
- Dithered disabled state on 1-bit e-ink page navigation buttons.
- On-device SD backup export/import and Web UI/PWA Merge vs. Replace backup transfer with optional settings.
- On-device Wi-Fi failure picker (saved networks, nearby scan, `+ New Wi-Fi` keyboard, and Offline AP fallback).

## [0.2.0] - 2026-12-07
### Added
- Two-stage frontlight Auto-Dim (5% at 30s, off at 60s) with level-preserving wake and Settings toggle.
- SD settings persistence (`papercode_settings.json`), AP+STA captive portal bridge, and M5Launcher deep-sleep reboot.

## [0.1.0] - 2026-12-03
### Added
- Initial PaperCode firmware for LilyGO T5-4.7 E-Paper S3 Pro with Code 128 + QR rendering, Library/Playlists/Queue, per-barcode counters, touch keyboard/editor, BLE NUS + USB CDC + Wi-Fi SoftAP/STA sync, and offline PWA companion.
