#include "usb_serial_bridge.h"
#include "ble_manager.h"
#include "../config/app_config.h"

UsbSerialBridge UsbBridge;

UsbSerialBridge::UsbSerialBridge()
    : _lastClientMs(0), _needsPreview(false), _needsSettingsRefresh(false) {}

bool UsbSerialBridge::hasActiveClient() const {
    return (_lastClientMs != 0 && (millis() - _lastClientMs) < USB_CLIENT_ACTIVE_MS);
}

void UsbSerialBridge::processLine(const String &raw) {
    String line = raw;
    line.trim();
    if (line.length() == 0) return;

    if (line.startsWith(USB_CMD_PREFIX)) {
        line = line.substring(strlen(USB_CMD_PREFIX));
        line.trim();
    }
    if (!line.startsWith("{")) return;

    _lastClientMs = millis();
    String response = BleSync.executeExternalJson(line);
    if (BleSync.shouldPreview()) {
        BleSync.clearPreviewFlag();
        _needsPreview = true;
    }
    if (BleSync.shouldRefreshSettings()) {
        BleSync.clearSettingsRefreshFlag();
        _needsSettingsRefresh = true;
    }
    if (response.length() > 0) {
        Serial.print(USB_CMD_PREFIX);
        Serial.println(response);
    }
}

void UsbSerialBridge::handle() {
    while (Serial.available() > 0) {
        int ch = Serial.read();
        if (ch < 0 || ch == '\r') continue;
        if (ch == '\n') {
            if (_rxBuffer.length() > 0) {
                processLine(_rxBuffer);
                _rxBuffer = "";
            }
        } else if (_rxBuffer.length() < USB_MAX_RX_BYTES) {
            _rxBuffer += static_cast<char>(ch);
        }
    }
}
