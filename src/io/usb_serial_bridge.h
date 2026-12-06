#pragma once

#include <Arduino.h>

class UsbSerialBridge {
public:
    UsbSerialBridge();
    void handle();

    bool hasActiveClient() const;
    bool shouldPreview() const { return _needsPreview; }
    void clearPreviewFlag() { _needsPreview = false; }

    bool shouldRefreshSettings() const { return _needsSettingsRefresh; }
    void clearSettingsRefreshFlag() { _needsSettingsRefresh = false; }

private:
    String _rxBuffer;
    uint32_t _lastClientMs;
    bool _needsPreview;
    bool _needsSettingsRefresh;
    void processLine(const String &raw);
};

extern UsbSerialBridge UsbBridge;
