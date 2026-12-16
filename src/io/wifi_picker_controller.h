#pragma once

#include <Arduino.h>
#include <vector>
#include "../storage/settings_file.h"

struct ScannedWifiAp {
    String ssid;
    int rssi;
    bool secured;
    bool isSaved;
};

enum WifiPickerTab {
    WPT_SAVED = 0,
    WPT_SCAN
};

enum WifiPickerResult {
    WP_NONE = 0,
    WP_STAY,
    WP_CONNECT_SSID,
    WP_SCAN_NEARBY,
    WP_OPEN_KEYBOARD,
    WP_FALLBACK_AP,
    WP_CANCEL
};

enum WifiKbStage {
    WPK_NONE = 0,
    WPK_NEW_SSID,
    WPK_NEW_PASS,
    WPK_SCAN_PASS,
    WPK_EDIT_PASS
};

struct WifiPickerViewState {
    WifiPickerTab tab;
    String failedSsid;
    String statusMsg;
    size_t page;
    int confirmDeleteIdx;
    std::vector<SavedWifiNetwork> saved;
    std::vector<ScannedWifiAp> scanned;
};

class WifiPickerController {
public:
    WifiPickerController();
    void open(const String &failedSsid);
    void runScan();

    WifiPickerViewState buildViewState() const;
    WifiPickerResult handleTap(int16_t px, int16_t py);

    String getKeyboardPrompt() const;
    String getKeyboardInitialValue() const;
    size_t getKeyboardMaxLen() const;
    WifiPickerResult applyKeyboardValue(const String &val);
    void cancelKeyboard();
    const String &getSelectedSsid() const { return _selectedSsid; }

private:
    WifiPickerTab _tab;
    WifiKbStage _kbStage;
    String _failedSsid;
    String _statusMsg;
    String _pendingSsid;
    String _selectedSsid;
    size_t _page;
    int _confirmDeleteIdx;
    std::vector<SavedWifiNetwork> _saved;
    std::vector<ScannedWifiAp> _scanned;

    bool isSavedSsid(const String &ssid) const;
};

extern WifiPickerController WifiPicker;
