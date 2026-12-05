# PaperCode

M5Launcher-compatible ESP32-S3 firmware for displaying 1D Code 128 and 2D QR barcodes from a persistent Library, named Playlists, and Active Queue on the **LilyGO T5-4.7 E-Paper S3 Pro** (`960×540` ED047TC1).

## Directory Map

```text
PaperCode/
├── boards/
│   └── T5-ePaper-S3-Pro.json    # ESP32-S3 16MB QIO Flash + 8MB OPI PSRAM board definition
├── docs/
│   └── index.html               # Static Web Bluetooth (BLE) companion app for GitHub Pages
├── src/
│   ├── config/
│   │   ├── app_config.h         # Wi-Fi STA/AP, mDNS, BLE NUS UUIDs, NVS keys, timeouts, default seeds
│   │   ├── code128_table.h      # ISO/IEC 15417 Code 128 pattern table
│   │   ├── hardware_pins.h      # Verified T5-S3-Pro GPIOs, I2C addresses, BQ25896/BQ27220 regs
│   │   ├── roboto_black_32.h    # FastEPD BB_FONT_SMALL title font data
│   │   └── ui_config.h          # 960×540 status bar, layout coordinates, frontlight presets, touch zones
│   ├── core/
│   │   ├── barcode_engine.h/.cpp# Pure Code 128 + QR rendering logic (callback-based)
│   │   ├── queue_manager.h/.cpp # Master Library, Playlists, and Active Queue state machine
│   │   └── queue_serializer.cpp # Backward-compatible v1/v2 JSON serialization
│   ├── storage/
│   │   └── storage_adapter.h/.cpp# MicroSD (SPI) -> LittleFS fallback & NVS prefs (index, Wi-Fi, sleep, light)
│   ├── io/
│   │   ├── ble_commands.cpp     # Core BLE JSON & text command parser
│   │   ├── ble_library_cmds.cpp # BLE commands for Library, Playlists, Queue, and Settings
│   │   ├── ble_manager.h/.cpp   # NimBLE NUS server, mobile-compatible ADV+ScanResp, MTU chunking
│   │   ├── button_manager.h/.cpp# S3 physical button debounce & click/double-click/long-press FSM
│   │   ├── device_identity.h/.cpp# ESP32 STA/AP/BLE MAC reader & PaperCode-XXXX identifier builder
│   │   ├── display_internal.h   # Internal FastEPD sharing header for display modules
│   │   ├── display_browser.cpp  # On-device Queue, Library, Playlists, and Settings UI
│   │   ├── display_manager.h/.cpp# FastEPD core renderer and 4-button barcode footer
│   │   ├── display_portals.cpp  # Wi-Fi LAN, Wi-Fi Offline AP, and BLE Sync portal screens with MAC
│   │   ├── display_status.cpp   # Status bar renderer (Wi-Fi/BT, Sun/Moon icons, Charging)
│   │   ├── display_empty.cpp    # Empty-queue screen with QR for the active management interface
│   │   ├── status_context.h/.cpp# Builds status bar + management QR info from the active sync mode
│   │   ├── browser_controller.h/.cpp # Touch controller for on-device Queue/Library/Playlists/Settings
│   │   ├── power_manager.h/.cpp # Frontlight PWM (GPIO 11, 5% steps), BQ25896 + BQ27220, deep sleep
│   │   ├── touch_manager.h/.cpp # GT911 edge-triggered landscape touch + top-bar Light/Sleep toggles
│   │   ├── web_library_routes.cpp# REST routes for Library, Playlists, Queue, and Settings
│   │   ├── web_server.h/.cpp    # Queue/State REST API & captive portal
│   │   ├── web_wifi_routes.cpp  # Wi-Fi STA + mDNS, SoftAP fallback, /api/wifi/* endpoints
│   │   └── web_ui.h             # Mobile-friendly Queue/Library/Playlists manager, Settings & scanner
│   └── main.cpp                 # Event loop: S3 button, touch, 3-state sync (OFF/Wi-Fi/BLE), sleep
├── barcodes.json                # Sample barcode queue (copy to SD root if desired)
└── platformio.ini               # PlatformIO build configuration (< 1.5 MB M5Launcher app0)
```

## Controls & Status Bar
- **S3 Function Button (`PCA9535 IO1_2`)**:
  - **Single click**: Next barcode (or exit Sync mode)
  - **Double click**: Enter/switch Sync Mode (`Wi-Fi` ↔ `Bluetooth BLE`)
  - **Long press (2s)**: Reboot back to M5Launcher (`ESP.restart()`)
- **Touchscreen (`GT911`)**:
  - **Left/Right halves or `< Prev` / `Next >`**: Navigate active queue (or exit Sync mode)
  - **`Library` footer button**: Open the on-device Browser (`Queue` | `Library` | `Playlists` | `Settings` | `Close`)
  - **Top-left status bar or `Sync` button**: Enter or toggle Sync mode (`Wi-Fi` ↔ `BLE`)
  - **Sun icon (`Light`)**: Cycle through `Off → Low → Med → High → Off` (3 configurable 5%-step presets adjustable in on-device `Settings`, Web UI, or BLE Companion)
  - **Moon icon (`Sleep`)**: Toggle 3-minute auto-sleep (slashed moon = disabled; inverted moon + `Zz` right before deep sleep)
- **Status Bar Indicators**:
  - Shows active queue position (`[1/5]`), wireless status (`WIFI:LAN`, `WIFI:AP`, `WIFI:AP CON`, `BT:WAITING`, `BT:CONNECTED`), Sun + 3-bar frontlight icon, Crescent Moon sleep icon, and battery + BQ25896/BQ27220 charging status (`⚡ CHG` / `FULL` / `USB PWR`).
- **BOOT Button (`GPIO 0`)**: Deep-sleep wake button (advances to next barcode on wake).

## Wireless Sync Options
1. **Wi-Fi Sync (`Wi-Fi LAN` with automatic `Offline SoftAP` fallback):**
   - If home/work Wi-Fi credentials are saved (via the Web UI **Wi-Fi** button or BLE), PaperCode connects to your router (`http://papercode.local` on desktop + LAN IP QR and STA MAC).
   - If no Wi-Fi is saved or the network is out of range, it automatically falls back to the offline hotspot (`PaperCode-XXXX` / `192.168.4.1`, displaying the AP MAC).
2. **Bluetooth (BLE) Sync (`NimBLE` Nordic UART Service):**
   - Advertises as `PaperCode-XXXX` (displaying BLE MAC on screen) while keeping your phone on normal Wi-Fi/5G.
   - Host `docs/index.html` on GitHub Pages (HTTPS, e.g. `https://ubertesla.github.io/PaperCode/`) and open it in **Android Chrome** (or Desktop Chrome/Edge, or **Bluefy** on iOS) to manage the Queue, Library, Playlists, Device Settings, and Wi-Fi credentials over BLE.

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
