#include "wifi_picker_controller.h"
#include "../config/app_config.h"
#include "../config/ui_config.h"
#include "../storage/storage_adapter.h"
#include <WiFi.h>

WifiPickerController WifiPicker;

WifiPickerController::WifiPickerController()
    : _tab(WPT_SAVED), _kbStage(WPK_NONE), _page(0), _confirmDeleteIdx(-1) {}

bool WifiPickerController::isSavedSsid(const String &ssid) const {
    for (const auto &net : _saved) {
        if (net.ssid == ssid) return true;
    }
    return false;
}

void WifiPickerController::open(const String &failedSsid) {
    _tab = WPT_SAVED;
    _kbStage = WPK_NONE;
    _failedSsid = failedSsid;
    _pendingSsid = "";
    _selectedSsid = "";
    _page = 0;
    _confirmDeleteIdx = -1;
    _saved = Storage.loadSavedWifiNetworks();
    _scanned.clear();
    _statusMsg = (failedSsid.length() > 0)
                     ? ("Failed to connect to \"" + failedSsid + "\". Choose or add Wi-Fi:")
                     : "No saved Wi-Fi connected. Choose or add Wi-Fi:";
}

void WifiPickerController::runScan() {
    WiFi.mode(WIFI_STA);
    WiFi.disconnect(true);
    delay(50);

    const int n = WiFi.scanNetworks(false, false);
    _saved = Storage.loadSavedWifiNetworks();
    _scanned.clear();

    for (int i = 0; i < n; i++) {
        String ssid = WiFi.SSID(i);
        ssid.trim();
        if (ssid.length() == 0) continue;
        const int rssi = WiFi.RSSI(i);
        const bool secured = (WiFi.encryptionType(i) != WIFI_AUTH_OPEN);
        bool exists = false;
        for (auto &ap : _scanned) {
            if (ap.ssid == ssid) {
                if (rssi > ap.rssi) ap.rssi = rssi;
                exists = true;
                break;
            }
        }
        if (!exists) _scanned.push_back({ssid, rssi, secured, isSavedSsid(ssid)});
    }
    WiFi.scanDelete();
    WiFi.mode(WIFI_OFF);

    for (size_t i = 0; i < _scanned.size(); i++) {
        for (size_t j = i + 1; j < _scanned.size(); j++) {
            if (_scanned[j].rssi > _scanned[i].rssi) {
                ScannedWifiAp tmp = _scanned[i];
                _scanned[i] = _scanned[j];
                _scanned[j] = tmp;
            }
        }
    }
    if (_scanned.size() > WIFI_SCAN_MAX_RESULTS) _scanned.resize(WIFI_SCAN_MAX_RESULTS);

    _tab = WPT_SCAN;
    _page = 0;
    _confirmDeleteIdx = -1;
    _statusMsg = _scanned.empty()
                     ? "No nearby networks found. Rescan or tap + New Wi-Fi."
                     : ("Found " + String(_scanned.size()) + " network(s). Tap one to join:");
}

WifiPickerViewState WifiPickerController::buildViewState() const {
    return {_tab, _failedSsid, _statusMsg, _page, _confirmDeleteIdx, _saved, _scanned};
}

WifiPickerResult WifiPickerController::handleTap(int16_t px, int16_t py) {
    if (py <= UI_WP_HEADER_H) {
        _confirmDeleteIdx = -1;
        return (px >= UI_WP_CLOSE_X) ? WP_CANCEL : WP_NONE;
    }

    if (py >= UI_WP_SUB_Y && py <= UI_WP_SUB_Y + UI_WP_SUB_H) {
        _confirmDeleteIdx = -1;
        if (px < UI_WP_TAB_SCAN_X) {
            _tab = WPT_SAVED;
            _page = 0;
            _saved = Storage.loadSavedWifiNetworks();
            return WP_STAY;
        }
        if (px < UI_WP_TAB_NEW_X) return WP_SCAN_NEARBY;
        _kbStage = WPK_NEW_SSID;
        _pendingSsid = "";
        return WP_OPEN_KEYBOARD;
    }

    const size_t totalItems = (_tab == WPT_SAVED) ? _saved.size() : _scanned.size();
    const size_t totalPages = max<size_t>(1, (totalItems + UI_WP_ITEMS_PER_PAGE - 1) / UI_WP_ITEMS_PER_PAGE);

    if (py >= TOUCH_ZONE_NAV_MIN_Y) {
        _confirmDeleteIdx = -1;
        if (px < TOUCH_ZONE_PREV_MAX_X) {
            if (_page > 0) { _page--; return WP_STAY; }
            return WP_NONE;
        }
        if (px <= TOUCH_ZONE_MENU_MAX_X) return WP_FALLBACK_AP;
        if ((_page + 1) < totalPages) { _page++; return WP_STAY; }
        return WP_NONE;
    }

    if (py < UI_WP_LIST_Y) { _confirmDeleteIdx = -1; return WP_NONE; }
    const int row = (py - UI_WP_LIST_Y) / UI_WP_ROW_STEP;
    const int offsetY = (py - UI_WP_LIST_Y) % UI_WP_ROW_STEP;
    const size_t idx = _page * UI_WP_ITEMS_PER_PAGE + static_cast<size_t>(row);
    if (row < 0 || row >= UI_WP_ITEMS_PER_PAGE || offsetY > UI_WP_ROW_H || idx >= totalItems) {
        _confirmDeleteIdx = -1;
        return WP_NONE;
    }

    if (_tab == WPT_SAVED) {
        if (px >= UI_WP_DEL_BTN_X) {
            if (_confirmDeleteIdx == row) {
                const String removedSsid = _saved[idx].ssid;
                Storage.removeWifiNetwork(removedSsid);
                _saved = Storage.loadSavedWifiNetworks();
                if (_page > 0 && _page * UI_WP_ITEMS_PER_PAGE >= _saved.size()) _page--;
                _confirmDeleteIdx = -1;
                _statusMsg = "Forgot \"" + removedSsid + "\".";
                return WP_STAY;
            }
            _confirmDeleteIdx = row;
            return WP_STAY;
        }
        _confirmDeleteIdx = -1;
        if (px >= UI_WP_PASS_BTN_X) {
            _pendingSsid = _saved[idx].ssid;
            _kbStage = WPK_EDIT_PASS;
            return WP_OPEN_KEYBOARD;
        }
        _selectedSsid = _saved[idx].ssid;
        return WP_CONNECT_SSID;
    }

    _confirmDeleteIdx = -1;

    const ScannedWifiAp &ap = _scanned[idx];
    if (ap.isSaved) {
        _selectedSsid = ap.ssid;
        return WP_CONNECT_SSID;
    }
    if (!ap.secured) {
        Storage.saveWifiNetwork(ap.ssid, "");
        _selectedSsid = ap.ssid;
        return WP_CONNECT_SSID;
    }
    _pendingSsid = ap.ssid;
    _kbStage = WPK_SCAN_PASS;
    return WP_OPEN_KEYBOARD;
}

String WifiPickerController::getKeyboardPrompt() const {
    if (_kbStage == WPK_NEW_SSID) return "New Wi-Fi SSID";
    return "Password: " + _pendingSsid;
}

String WifiPickerController::getKeyboardInitialValue() const {
    if (_kbStage == WPK_EDIT_PASS) {
        String pass;
        Storage.findSavedWifiPassword(_pendingSsid, pass);
        return pass;
    }
    return "";
}

size_t WifiPickerController::getKeyboardMaxLen() const {
    return (_kbStage == WPK_NEW_SSID) ? UI_WP_SSID_MAX_LEN : UI_WP_PASS_MAX_LEN;
}

WifiPickerResult WifiPickerController::applyKeyboardValue(const String &val) {
    if (_kbStage == WPK_NEW_SSID) {
        String ssid = val;
        ssid.trim();
        if (ssid.length() == 0) {
            _kbStage = WPK_NONE;
            return WP_STAY;
        }
        _pendingSsid = ssid;
        _kbStage = WPK_NEW_PASS;
        return WP_OPEN_KEYBOARD;
    }
    if (_kbStage == WPK_NEW_PASS || _kbStage == WPK_SCAN_PASS || _kbStage == WPK_EDIT_PASS) {
        Storage.saveWifiNetwork(_pendingSsid, val);
        _selectedSsid = _pendingSsid;
        _kbStage = WPK_NONE;
        return WP_CONNECT_SSID;
    }
    _kbStage = WPK_NONE;
    return WP_STAY;
}

void WifiPickerController::cancelKeyboard() {
    _kbStage = WPK_NONE;
    _pendingSsid = "";
}
