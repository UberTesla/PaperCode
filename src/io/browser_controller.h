#pragma once

#include <Arduino.h>
#include "power_manager.h"

enum BrowserTab {
    TAB_QUEUE = 0,
    TAB_LIBRARY,
    TAB_PLAYLISTS,
    TAB_SETTINGS
};

enum BrowserResult {
    BR_STAY = 0,
    BR_CLOSE_SHOW_BARCODE,
    BR_ENTER_WIFI,
    BR_ENTER_BLE,
    BR_REBOOT
};

struct BrowserViewState {
    BrowserTab tab;
    size_t page;
    int confirmDeleteIdx;
    bool sleepEnabled;
    uint8_t lightPct;
    uint8_t lightSlot;
    uint8_t lightPresets[LIGHT_PRESET_COUNT];
    PowerStatus power;
};

class BrowserController {
public:
    BrowserController();
    void open(BrowserTab tab = TAB_LIBRARY);
    BrowserViewState buildViewState(bool sleepEnabled) const;
    BrowserResult handleTap(int16_t px, int16_t py, bool &sleepEnabled);

private:
    BrowserTab _tab;
    size_t _page;
    int _confirmDeleteIdx;

    BrowserResult handleQueueTap(int16_t px, int16_t py);
    BrowserResult handleLibraryTap(int16_t px, int16_t py);
    BrowserResult handlePlaylistTap(int16_t px, int16_t py);
    BrowserResult handleSettingsTap(int16_t px, int16_t py, bool &sleepEnabled);
    size_t getTotalItemsForTab() const;
    void handleFooterPaging(int16_t px, size_t totalItems);
};

extern BrowserController Browser;
