#pragma once

#include <Arduino.h>
#include "../core/queue_manager.h"

class DisplayManager {
public:
    DisplayManager();
    bool begin();
    void powerOff();

    void showBarcode(const BarcodeItem &item, size_t index, size_t total, bool isSD);
    void showWifiPortal(const String &ssid, const String &pass, const String &ip);
    void showWifiLanPortal(const String &ssid, const String &ip, const String &mdnsHost);
    void showBlePortal(const String &deviceName, bool connected, const String &companionUrl);
    void showMessage(const String &title, const String &message);
    void showSleepBadge();

    bool readExpanderButtonS3();

private:
    bool _initialized;

    void drawStatusBar(size_t index, size_t total, bool isSD);
    void drawNavigationBar();
    void drawSyncFooter(const String &centerLabel);
    void drawCenteredText(const String &text, int32_t y, int32_t minX, int32_t maxX, bool titleFont, uint8_t color);
    void updateScreen();
};

extern DisplayManager Display;
