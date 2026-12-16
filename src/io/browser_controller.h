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
    BR_NONE = 0,
    BR_STAY,
    BR_CLOSE_SHOW_BARCODE,
    BR_NEW_BARCODE,
    BR_EDIT_BARCODE,
    BR_NEW_PLAYLIST,
    BR_EDIT_PLAYLIST,
    BR_ENTER_BLE,
    BR_ENTER_AP,
    BR_ENTER_LAN,
    BR_OPEN_WIFI_PICKER,
    BR_REBOOT,
    BR_SETTINGS_RESTORED
};

struct BrowserViewState {
    BrowserTab tab;
    size_t page;
    int confirmDeleteIdx;
    bool confirmResetCounters;
    uint8_t confirmImportMode;
    bool hasBackupFile;
    bool storageMounted;
    bool sleepEnabled;
    bool autoDimEnabled;
    bool s3WakeEnabled;
    uint8_t lightPct;
    uint8_t lightSlot;
    uint8_t lightPresets[LIGHT_PRESET_COUNT];
    String storageLabel;
    String statusNotice;
    PowerStatus power;
};

class BrowserController {
public:
    BrowserController();
    void open(BrowserTab tab = TAB_LIBRARY);
    BrowserViewState buildViewState(bool sleepEnabled, bool autoDimEnabled, bool s3WakeEnabled) const;
    BrowserResult handleTap(int16_t px, int16_t py, bool &sleepEnabled, bool &autoDimEnabled, bool &s3WakeEnabled, bool wokeAutoDim);
    const String &getTargetId() const { return _targetId; }

private:
    BrowserTab _tab;
    size_t _page;
    int _confirmDeleteIdx;
    bool _confirmResetCounters;
    uint8_t _confirmImportMode;
    String _targetId;
    String _statusNotice;

    BrowserResult handleQueueTap(int16_t px, int16_t py);
    BrowserResult handleLibraryTap(int16_t px, int16_t py);
    BrowserResult handlePlaylistTap(int16_t px, int16_t py);
    BrowserResult handleSettingsTap(int16_t px, int16_t py, bool &sleepEnabled, bool &autoDimEnabled, bool &s3WakeEnabled, bool wokeAutoDim);
    bool handleFooterPaging(int16_t px, size_t totalItems);
};

extern BrowserController Browser;
