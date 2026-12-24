#!/usr/bin/env bash
set -euo pipefail

# Run from repository root: ./emulator/build.sh
OUT_DIR="./emulator/build"
LIB_DEPS="./.pio/libdeps/T5-ePaper-S3-Pro"

if ! command -v em++ >/dev/null 2>&1; then
    echo "Error: em++ not found on PATH. Activate emsdk first (e.g. source ./emsdk_env.sh)." >&2
    exit 1
fi

if [[ ! -d "$LIB_DEPS/ArduinoJson/src" || ! -d "$LIB_DEPS/QRCode/src" || ! -d "$LIB_DEPS/FastEPD/src" ]]; then
    echo "Error: Missing PlatformIO libs under $LIB_DEPS. Run: pio pkg install -e T5-ePaper-S3-Pro" >&2
    exit 1
fi

mkdir -p "$OUT_DIR"

echo "[1/2] Compiling QRCode (C99)..."
emcc -std=c99 -O2 -I "$LIB_DEPS/QRCode/src" -c "$LIB_DEPS/QRCode/src/qrcode.c" -o "$OUT_DIR/qrcode.o"

echo "[2/2] Building PaperCode WASM emulator..."
em++ -std=c++17 -O2 \
    -DPAPERCODE_EMULATOR -DARDUINO=100 \
    -DARDUINOJSON_ENABLE_ARDUINO_STREAM=0 -DARDUINOJSON_ENABLE_ARDUINO_PRINT=0 \
    -I "./emulator/mocks" \
    -I "./src" \
    -I "$LIB_DEPS/ArduinoJson/src" \
    -I "$LIB_DEPS/QRCode/src" \
    -I "$LIB_DEPS/FastEPD/src" \
    ./src/main.cpp \
    ./src/core/barcode_engine.cpp \
    ./src/core/queue_manager.cpp \
    ./src/core/queue_library_ops.cpp \
    ./src/core/queue_serializer.cpp \
    ./src/storage/settings_file.cpp \
    ./src/io/display_manager.cpp \
    ./src/io/display_status.cpp \
    ./src/io/display_browser.cpp \
    ./src/io/display_editor.cpp \
    ./src/io/display_keyboard.cpp \
    ./src/io/display_empty.cpp \
    ./src/io/display_portals.cpp \
    ./src/io/display_wifi_picker.cpp \
    ./src/io/browser_controller.cpp \
    ./src/io/editor_controller.cpp \
    ./src/io/keyboard_controller.cpp \
    ./src/io/wifi_picker_controller.cpp \
    ./src/io/button_manager.cpp \
    ./src/io/touch_manager.cpp \
    ./src/io/power_frontlight.cpp \
    ./src/io/status_context.cpp \
    ./src/io/usb_serial_bridge.cpp \
    ./src/io/ble_commands.cpp \
    ./src/io/ble_library_cmds.cpp \
    ./emulator/hal/display_hal_canvas.cpp \
    ./emulator/hal/emu_storage.cpp \
    ./emulator/hal/emu_platform_stubs.cpp \
    ./emulator/hal/emu_entry.cpp \
    "$OUT_DIR/qrcode.o" \
    --no-entry \
    -sMODULARIZE=1 \
    -sEXPORT_NAME=PaperCodeEmu \
    -sALLOW_MEMORY_GROWTH=1 \
    -sEXPORTED_FUNCTIONS='["_emu_init","_emu_reset","_emu_tick","_emu_touch","_emu_set_s3","_emu_set_boot","_emu_wake","_emu_set_battery","_emu_get_framebuffer","_emu_get_refresh_seq","_emu_get_last_refresh_kind","_emu_get_full_refresh_count","_emu_get_partial_refresh_count","_emu_get_dirty_rect","_emu_get_frontlight_pct","_emu_get_sleep_state","_emu_serial_rx","_emu_serial_pop_tx","_emu_get_storage_json","_emu_load_storage_json","_malloc","_free"]' \
    -sEXPORTED_RUNTIME_METHODS='["HEAPU8","HEAP32","ccall","cwrap","UTF8ToString","stringToUTF8","lengthBytesUTF8"]' \
    -o "$OUT_DIR/papercode_emu.js"

echo "Done: $OUT_DIR/papercode_emu.js (+ .wasm)"
