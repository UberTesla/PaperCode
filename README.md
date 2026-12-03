# PaperCode

M5Launcher-compatible ESP32-S3 firmware for displaying 1D Code 128 and 2D QR barcodes from an ordered queue on the **LilyGO T5-4.7 E-Paper S3 Pro** (`960×540` ED047TC1).

## Directory Map

```text
PaperCode/
├── boards/
│   └── T5-ePaper-S3-Pro.json    # ESP32-S3 16MB QIO Flash + 8MB OPI PSRAM board definition
├── docs/
│   └── index.html               # Static Web Bluetooth (BLE) companion app for GitHub Pages
├── src/
│   ├── config/
│   │   ├── app_config.h         # Wi-Fi STA/AP, mDNS, BLE NUS UUIDs, timeouts, default queue
│   │   ├── code128_table.h      # ISO/IEC 15417 Code 128 pattern table
│   │   ├── hardware_pins.h      # Verified T5-S3-Pro GPIOs, I2C addresses, FastEPD panel ID
│   │   ├── roboto_black_40.h    # Title font data
│   │   └── ui_config.h          # 960×540 layout coordinates and touch hit-zones
│   ├── core/
│   │   ├── barcode_engine.h/.cpp# Pure Code 128 + QR rendering logic (callback-based)
│   │   └── queue_manager.h/.cpp # Ordered queue state and JSON import/export
│   ├── storage/
│   │   └── storage_adapter.h/.cpp# MicroSD (SPI) -> LittleFS fallback & NVS prefs (index + Wi-Fi)
│   ├── io/
│   │   ├── ble_commands.cpp     # BLE command parser and JSON queue/Wi-Fi responders
│   │   ├── ble_manager.h/.cpp   # NimBLE Nordic UART Service (NUS) server, RX/TX framing
│   │   ├── display_internal.h   # Internal FastEPD sharing header for display modules
│   │   ├── display_manager.h/.cpp# FastEPD core renderer (BB_PANEL_EPDIY_V7, PCA9535, TPS651851)
│   │   ├── display_portals.cpp  # Wi-Fi LAN, Wi-Fi Offline AP, and BLE Sync portal screens
│   │   ├── power_manager.h/.cpp # Frontlight PWM (GPIO 11), BQ27220 (0x55) gauge, deep sleep
│   │   ├── touch_manager.h/.cpp # GT911 edge-triggered landscape touch (SDA=39, SCL=40)
│   │   ├── web_server.h/.cpp    # Queue REST API & captive portal
│   │   ├── web_wifi_routes.cpp  # Wi-Fi STA + mDNS, SoftAP fallback, /api/wifi/* endpoints
│   │   └── web_ui.h             # Mobile-friendly queue manager, Wi-Fi settings & scanner
│   └── main.cpp                 # Event loop: S3 button, touch, 3-state sync (OFF/Wi-Fi/BLE), sleep
├── barcodes.json                # Sample barcode queue (copy to SD root if desired)
└── platformio.ini               # PlatformIO build configuration (< 1.5 MB M5Launcher app0)
```

## Controls
- **S3 Function Button (`PCA9535 IO1_2`)**:
  - **Single click**: Next barcode (or exit Sync mode)
  - **Double click**: Enter/switch Sync Mode (`Wi-Fi` ↔ `Bluetooth BLE`)
  - **Long press (2s)**: Reboot back to M5Launcher (`ESP.restart()`)
- **Touchscreen (`GT911`)**:
  - Tap left/right halves or `< Prev` / `Next >` to navigate (or exit Sync mode)
  - Tap top bar or `Sync` / `Switch to BLE` / `Switch to Wi-Fi` button to enter or toggle Sync mode
- **BOOT Button (`GPIO 0`)**: Deep-sleep wake button (advances to next barcode on wake).

## Wireless Sync Options
1. **Wi-Fi Sync (`Wi-Fi LAN` with automatic `Offline SoftAP` fallback):**
   - If home/work Wi-Fi credentials are saved (via the Web UI **Wi-Fi** button or BLE), PaperCode connects to your router (`http://papercode.local` + LAN IP QR) so your phone keeps internet access.
   - If no Wi-Fi is saved or the network is out of range, it automatically falls back to the offline hotspot (`PaperCode` / `192.168.4.1`).
2. **Bluetooth (BLE) Sync (`NimBLE` Nordic UART Service):**
   - Keeps your phone on normal Wi-Fi/5G.
   - Host `docs/index.html` on GitHub Pages (HTTPS, e.g. `https://ubertesla.github.io/PaperCode/`) and open it in **Android Chrome** to manage the queue, scan barcodes with your phone camera, or configure Wi-Fi credentials over BLE. (Any BLE UART terminal app also works with JSON or `list`/`next`/`prev`/`save`/`reboot`.)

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
