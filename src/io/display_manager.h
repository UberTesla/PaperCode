#pragma once

#include <Arduino.h>
#include "power_manager.h"
#include "browser_controller.h"
#include "../core/queue_manager.h"

struct KeyboardViewState;
struct EditorViewState;
struct WifiPickerViewState;

struct StatusBarContext {
    size_t index;
    size_t total;
    bool isSD;
    String storageLabel;
    String playlistName;
    String connBadge;
    bool connInverted;
    uint8_t frontlight;
    uint8_t lightSlot;
    bool sleepEnabled;
    bool sleeping;
    PowerStatus power;
    String mgmtQrPayload;
    String mgmtLine1;
    String mgmtLine2;
};

class DisplayManager {
public:
    DisplayManager();
    bool begin();
    void powerOff();
    void powerSleepLight();
    void clearExpanderInterrupt();

    void showBarcode(const BarcodeItem &item, const StatusBarContext &status);
    void showEmptyQueue(const StatusBarContext &status);
    void showBrowser(const BrowserViewState &view);
    void showEditor(const EditorViewState &view);
    void showKeyboard(const KeyboardViewState &view);
    void showWifiPicker(const WifiPickerViewState &view);
    void showWifiPortal(const String &ssid, const String &pass, const String &ip, const String &apMac, int clients, bool hasSavedWifi);
    void showWifiLanPortal(const String &ssid, const String &ip, const String &mdnsHost, const String &staMac, const String &portalUrl);
    void showWifiPortalBridge(const String &staSsid, const String &staMac, const String &apSsid,
                              const String &apPass, const String &apIp, const String &portalSummary);
    void showBlePortal(const String &deviceName, const String &bleMac, bool connected, const String &companionUrl);
    void showMessage(const String &title, const String &message);
    void showSleepBadge(const StatusBarContext &status);
    void partialUpdate(int32_t x, int32_t y, int32_t w, int32_t h);

    bool readExpanderButtonS3();

private:
    bool _initialized;

    void drawStatusBar(const StatusBarContext &ctx);
    void drawPill(int32_t x, int32_t y, int32_t w, int32_t h, const String &label, bool inverted);
    void drawBatteryAndCharge(const PowerStatus &ps);
    void drawCounterWidget(int32_t count);
    void drawNavigationBar(bool canPage = true);
    void drawSyncFooter(const String &centerLabel);
    void drawCenteredText(const String &text, int32_t y, int32_t minX, int32_t maxX, bool titleFont, uint8_t color);
    void drawCenteredBoldSub(const String &text, int32_t y, int32_t minX, int32_t maxX, uint8_t color);
    void updateScreen(bool partial = false);
};

extern DisplayManager Display;
