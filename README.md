# PaperCode

M5Launcher-compatible ESP32-S3 firmware for displaying 1D Code 128 and 2D QR barcodes from a persistent Library, named Playlists, and Active Queue on the **LilyGO T5-4.7 E-Paper S3 Pro** (`960×540` ED047TC1).

## Directory Map

```text
PaperCode/
├── boards/
│   └── T5-ePaper-S3-Pro.json    # ESP32-S3 16MB QIO Flash + 8MB OPI PSRAM board definition
├── docs/
│   ├── index.html               # Offline-capable PWA companion (Web Bluetooth + Web Serial USB)
│   ├── manifest.webmanifest     # PWA app manifest
│   ├── icon.svg                 # PWA icon
│   └── sw.js                    # Service Worker for offline PWA shell caching
├── emulator/
│   ├── config/emulator_config.js# Emulator palette, timings, shortcuts, and USB presets
│   ├── hal/                     # 960×540 1-bit canvas DisplayHal, storage, and platform stubs
│   ├── mocks/                   # Minimal Arduino/ESP32 header shims for WASM compilation
│   ├── build.ps1 / build.sh     # Emscripten WASM build scripts (relative paths)
│   ├── serve.mjs                # Zero-dependency local static server
│   ├── index.html / styles.css / emulator.js # Monochrome canvas UI & input controls
│   └── README.md                # Emulator build and usage instructions
├── src/
│   ├── hal/
│   │   ├── display_hal.h        # Pure C++ DisplayHal interface (1-bit draw + full/partial refresh)
│   │   └── display_hal_fastepd.cpp # ESP32-S3 FastEPD implementation (#ifndef PAPERCODE_EMULATOR)
│   ├── config/
│   │   ├── app_config.h         # Wi-Fi, captive portal probe, USB CDC, BLE NUS UUIDs, NVS keys
│   │   ├── code128_table.h      # ISO/IEC 15417 Code 128 pattern table
│   │   ├── hardware_pins.h      # Verified T5-S3-Pro GPIOs, I2C addresses, BQ25896/BQ27220 regs
│   │   ├── roboto_black_20.h    # Bold FastEPD font for barcode values & subtitles
│   │   ├── roboto_black_32.h    # FastEPD BB_FONT_SMALL title font data
│   │   └── ui_config.h          # 960×540 status bar, counter, keyboard, editor, and touch zones
│   ├── core/
│   │   ├── barcode_engine.h/.cpp# Pure Code 128 + QR rendering logic (callback-based)
│   │   ├── queue_manager.h/.cpp # Queue navigation, item updates, and counters
│   │   ├── queue_library_ops.cpp# Master Library (soft-delete) and Playlist operations
│   │   └── queue_serializer.cpp # Backward-compatible v1/v2 JSON serialization
│   ├── storage/
│   │   ├── settings_file.h/.cpp # Settings & backup JSON serializer (SD/LittleFS)
│   │   └── storage_adapter.h/.cpp# MicroSD (SPI) -> LittleFS fallback & NVS prefs
│   ├── io/
│   │   ├── ble_commands.cpp     # Shared BLE/USB JSON & text command parser
│   │   ├── ble_library_cmds.cpp # BLE/USB commands for Library, Playlists, Counters, Portal, Settings
│   │   ├── ble_manager.h/.cpp   # NimBLE NUS server, mobile ADV+ScanResp, MTU chunking
│   │   ├── browser_controller.h/.cpp # On-device Queue/Library/Playlists/Settings touch controller
│   │   ├── button_manager.h/.cpp# S3 physical button debounce & click/double-click/long-press FSM
│   │   ├── device_identity.h/.cpp# ESP32 STA/AP/BLE MAC reader & PaperCode-XXXX identifier builder
│   │   ├── display_browser.cpp  # On-device Queue, Library, Playlists, and Settings UI
│   │   ├── display_editor.cpp   # On-device Barcode & Playlist editor screen
│   │   ├── display_empty.cpp    # Empty-queue screen with QR for the active management interface
│   │   ├── display_internal.h   # Internal DisplayHal sharing header for display modules
│   │   ├── display_keyboard.cpp # On-device landscape touch keyboard
│   │   ├── display_manager.h/.cpp# FastEPD core renderer, bold subtitles, counter widget, 4-btn footer
│   │   ├── display_portals.cpp  # Wi-Fi LAN, Offline AP, and BLE Sync portal screens with MAC
│   │   ├── display_status.cpp   # Status bar (top-center Light, Moon, Zz Sleep Now, Charge)
│   │   ├── display_wifi_picker.cpp# On-device Wi-Fi saved/scan/add picker screen
│   │   ├── editor_controller.h/.cpp # On-device Barcode & Playlist editing state machine
│   │   ├── keyboard_controller.h/.cpp # QWERTY/symbol touch keyboard controller
│   │   ├── power_frontlight.cpp # Frontlight PWM presets, auto-dim & level-preserving wake
│   │   ├── power_manager.h/.cpp # BQ25896/BQ27220 telemetry, deep & light sleep, M5Boot
│   │   ├── status_context.h/.cpp# Builds status bar + empty-queue management QR context
│   │   ├── touch_manager.h/.cpp # GT911 edge-triggered landscape touch + top-bar & counter zones
│   │   ├── usb_serial_bridge.h/.cpp # USB CDC Serial (`PC:{...}`) companion protocol
│   │   ├── web_library_routes.cpp# REST routes for Library, Playlists, Counters, and Settings
│   │   ├── web_queue_routes.cpp # REST routes for Queue state, add/delete/reorder/export/import
│   │   ├── web_server.h/.cpp    # Web server lifecycle, static UI, & SoftAP captive portal
│   │   ├── web_wifi_routes.cpp  # Wi-Fi STA + mDNS, SoftAP, /api/wifi/* & captive portal routes
│   │   ├── web_ui.h             # Mobile-friendly manager, AP reconnect banner, portal tools, scanner
│   │   ├── wifi_picker_controller.h/.cpp# On-device Wi-Fi picker & scan/connect FSM
│   │   └── wifi_portal_probe.h/.cpp # Raw WiFiClient captive-portal detector & auto-accept helper
│   └── main.cpp                 # Event loop: S3 button, touch, USB, least-lag sync, sleep
├── barcodes.json                # Sample barcode queue (copy to SD root if desired)
└── platformio.ini               # PlatformIO build configuration (< 1.5 MB M5Launcher app0)
```

## Controls & Status Bar
- **S3 Function Button (`PCA9535 IO1_2`)**:
  - **Single click**: Next barcode (or exit Sync/Browser)
  - **Double click**: Cycle Sync Mode in least-lag order (`BLE` → `Offline AP` → `Wi-Fi LAN` if saved)
  - **Long press (2s)**: Reboot back to M5Launcher (`ESP.restart()`)
  - **S3 Wake (optional in Settings)**: Uses ESP32-S3 Light Sleep (`GPIO 38` interrupt) to wake & advance to the next barcode on S3 press; when disabled, uses ultra-low-power Deep Sleep (`BOOT` `GPIO 0` wakes).
- **Touchscreen (`GT911`)**:
  - **Left/Right halves or `< Prev` / `Next >`**: Navigate active queue (or exit portal; empty queue keeps radio active and shows management QR)
  - **`Library` footer button**: Open on-device `Queue` | `Library` | `Playlists` | `Settings` browser, including full on-device `+ New` / `Edit` touch keyboard, playlist editor, backup export/import (Merge or Replace), and Wi-Fi network picker
  - **Top-center Sun bar (`Light`)**: Cycle through `Off → Low → Med → High → Off` (3 configurable 5%-step presets; optional Auto-Dim steps down to 5% after 30s and off after 60s, waking cleanly without changing level)
  - **Moon icon**: Toggle 3-minute auto-sleep (slashed moon = disabled)
  - **`Zz` icon**: **Sleep Now** immediately (shows `SLEEPING` badge and sleeps)
  - **Bottom-right Counter (`-` | `# N +`)**: Increment/decrement per-barcode persistent counter
- **BOOT Button (`GPIO 0`)**: Wake button (advances to next barcode on wake).

## Wireless & USB Sync Options
1. **Bluetooth (BLE) Sync**: Instant startup (`PaperCode-XXXX`), works with the offline-capable PWA at `docs/index.html` (Android/Desktop Chrome/Edge, or Bluefy on iOS).
2. **USB CDC Mode**: Plug USB-C into a computer and click **Connect USB** in `docs/index.html` (or send `PC:{"cmd":"state"}` at 115200 baud).
3. **Offline SoftAP (`PaperCode-XXXX` / `192.168.4.1`)**: Direct hotspot with an on-page Wi-Fi reconnect banner.
4. **Wi-Fi LAN (`http://papercode.local` + IP QR)**: Includes captive-portal detection, auto-accept/custom form submit tools, an AP+STA captive portal bridge when guest portals need manual action, and an on-device Wi-Fi Picker if saved LAN connections fail.

## Build & Flash via USB (Development)
```powershell
pio run
pio run -t upload --upload-port COM8
pio device monitor --port COM8 --baud 115200
```

## Deploying via M5Launcher
1. Re-flash **M5Launcher** for the LilyGO T5-4.7 S3 Pro using M5Burner or `esptool`.
2. Verify `.pio/build/T5-ePaper-S3-Pro/firmware.bin` is under **1.5 MB (1,572,864 bytes)** so it fits `app0`.
3. Load `firmware.bin` via a **FAT32 MicroSD card** or **M5Launcher WebUI**.
