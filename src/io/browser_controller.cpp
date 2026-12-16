#include "browser_controller.h"
#include "../config/ui_config.h"
#include "../core/queue_manager.h"
#include "../storage/storage_adapter.h"

BrowserController Browser;

BrowserController::BrowserController()
    : _tab(TAB_LIBRARY), _page(0), _confirmDeleteIdx(-1), _confirmResetCounters(false), _confirmImportMode(0) {}

void BrowserController::open(BrowserTab tab) {
    _tab = tab;
    _page = 0;
    _confirmDeleteIdx = -1;
    _confirmResetCounters = false;
    _confirmImportMode = 0;
    _targetId = "";
    _statusNotice = "";
}

BrowserViewState BrowserController::buildViewState(bool sleepEnabled, bool autoDimEnabled, bool s3WakeEnabled) const {
    BrowserViewState view;
    view.tab = _tab;
    view.page = _page;
    view.confirmDeleteIdx = _confirmDeleteIdx;
    view.confirmResetCounters = _confirmResetCounters;
    view.confirmImportMode = _confirmImportMode;
    view.hasBackupFile = Storage.hasBackupFile();
    view.storageMounted = Storage.isMounted();
    view.sleepEnabled = sleepEnabled;
    view.autoDimEnabled = autoDimEnabled;
    view.s3WakeEnabled = s3WakeEnabled;
    view.lightPct = Power.getFrontlightPercent();
    view.lightSlot = Power.getActiveLightSlot();
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) {
        view.lightPresets[i] = Power.getLightPreset(i);
    }
    view.storageLabel = Storage.storageLabel();
    view.statusNotice = _statusNotice;
    view.power = Power.readPowerStatus();
    return view;
}

bool BrowserController::handleFooterPaging(int16_t px, size_t totalItems) {
    const size_t totalPages = max<size_t>(1, (totalItems + UI_BR_ITEMS_PER_PAGE - 1) / UI_BR_ITEMS_PER_PAGE);
    if (px < TOUCH_ZONE_PREV_MAX_X && _page > 0) {
        _page--;
        _confirmDeleteIdx = -1;
        return true;
    }
    if (px > TOUCH_ZONE_MENU_MAX_X && (_page + 1) < totalPages) {
        _page++;
        _confirmDeleteIdx = -1;
        return true;
    }
    return false;
}

BrowserResult BrowserController::handleTap(int16_t px, int16_t py, bool &sleepEnabled, bool &autoDimEnabled, bool &s3WakeEnabled, bool wokeAutoDim) {
    if (py <= UI_BR_TAB_H) {
        _confirmDeleteIdx = -1;
        _confirmResetCounters = false;
        _confirmImportMode = 0;
        _statusNotice = "";
        for (int i = 0; i < UI_BR_TAB_COUNT; i++) {
            if (px >= UI_BR_TAB_BOUNDS[i] && px < UI_BR_TAB_BOUNDS[i + 1]) {
                if (i == 4) return BR_CLOSE_SHOW_BARCODE;
                _tab = static_cast<BrowserTab>(i);
                _page = 0;
                return BR_STAY;
            }
        }
        return BR_STAY;
    }

    if (_tab == TAB_QUEUE) return handleQueueTap(px, py);
    if (_tab == TAB_LIBRARY) return handleLibraryTap(px, py);
    if (_tab == TAB_PLAYLISTS) return handlePlaylistTap(px, py);
    return handleSettingsTap(px, py, sleepEnabled, autoDimEnabled, s3WakeEnabled, wokeAutoDim);
}

BrowserResult BrowserController::handleQueueTap(int16_t px, int16_t py) {
    const size_t total = Queue.count();
    if (py >= TOUCH_ZONE_NAV_MIN_Y) {
        if (px >= TOUCH_ZONE_PREV_MAX_X && px <= TOUCH_ZONE_MENU_MAX_X) {
            if (total == 0) return BR_NONE;
            Queue.clearQueue();
            _page = 0;
            return BR_STAY;
        }
        return handleFooterPaging(px, total) ? BR_STAY : BR_NONE;
    }

    const int row = (py - UI_BR_LIST_Y) / UI_BR_ROW_STEP;
    const size_t idx = _page * UI_BR_ITEMS_PER_PAGE + static_cast<size_t>(row);
    if (row < 0 || row >= UI_BR_ITEMS_PER_PAGE || idx >= total) return BR_STAY;

    if (px < UI_BR_Q_UP_MIN_X) {
        Queue.setActiveIndex(static_cast<int>(idx));
        return BR_CLOSE_SHOW_BARCODE;
    }
    if (px <= UI_BR_Q_UP_MAX_X) {
        if (idx == 0) return BR_NONE;
        Queue.move(idx, idx - 1);
    } else if (px >= UI_BR_Q_DN_MIN_X && px <= UI_BR_Q_DN_MAX_X) {
        if ((idx + 1) >= total) return BR_NONE;
        Queue.move(idx, idx + 1);
    } else if (px >= UI_BR_Q_REM_MIN_X && px <= UI_BR_Q_REM_MAX_X) {
        Queue.remove(idx);
        if (_page > 0 && _page * UI_BR_ITEMS_PER_PAGE >= Queue.count()) _page--;
    }
    return BR_STAY;
}

BrowserResult BrowserController::handleLibraryTap(int16_t px, int16_t py) {
    const std::vector<BarcodeItem> lib = Queue.getVisibleLibrary();
    if (py >= TOUCH_ZONE_NAV_MIN_Y) {
        if (px >= TOUCH_ZONE_PREV_MAX_X && px <= TOUCH_ZONE_MENU_MAX_X) {
            _confirmDeleteIdx = -1;
            return BR_NEW_BARCODE;
        }
        return handleFooterPaging(px, lib.size()) ? BR_STAY : BR_NONE;
    }

    const int row = (py - UI_BR_LIST_Y) / UI_BR_ROW_STEP;
    const size_t idx = _page * UI_BR_ITEMS_PER_PAGE + static_cast<size_t>(row);
    if (row < 0 || row >= UI_BR_ITEMS_PER_PAGE || idx >= lib.size()) return BR_STAY;

    const String id = lib[idx].id;
    if (px < UI_BR_L_ADD_MIN_X) {
        _confirmDeleteIdx = -1;
        const auto &qIds = Queue.getQueueIds();
        int qIdx = -1;
        for (size_t i = 0; i < qIds.size(); i++) {
            if (qIds[i] == id) { qIdx = static_cast<int>(i); break; }
        }
        if (qIdx < 0) {
            Queue.addToQueueById(id);
            qIdx = static_cast<int>(Queue.count()) - 1;
        }
        Queue.setActiveIndex(max(0, qIdx));
        return BR_CLOSE_SHOW_BARCODE;
    }
    if (px <= UI_BR_L_ADD_MAX_X) {
        _confirmDeleteIdx = -1;
        Queue.addToQueueById(id);
    } else if (px >= UI_BR_L_EDIT_MIN_X && px <= UI_BR_L_EDIT_MAX_X) {
        _confirmDeleteIdx = -1;
        _targetId = id;
        return BR_EDIT_BARCODE;
    } else if (px >= UI_BR_L_DEL_MIN_X && px <= UI_BR_L_DEL_MAX_X) {
        if (_confirmDeleteIdx == row) {
            Queue.deleteLibraryItem(id);
            _confirmDeleteIdx = -1;
            if (_page > 0 && _page * UI_BR_ITEMS_PER_PAGE >= Queue.getVisibleLibrary().size()) _page--;
        } else {
            _confirmDeleteIdx = row;
        }
    }
    return BR_STAY;
}

BrowserResult BrowserController::handlePlaylistTap(int16_t px, int16_t py) {
    const auto &pls = Queue.getPlaylists();
    if (py >= TOUCH_ZONE_NAV_MIN_Y) {
        const size_t totalPages = max<size_t>(1, (pls.size() + UI_BR_ITEMS_PER_PAGE - 1) / UI_BR_ITEMS_PER_PAGE);
        _confirmDeleteIdx = -1;
        if (px < TOUCH_NAV4_PREV_MAX_X) {
            if (_page > 0) { _page--; return BR_STAY; }
            return BR_NONE;
        }
        if (px <= TOUCH_NAV4_LIB_MAX_X) {
            return BR_NEW_PLAYLIST;
        }
        if (px <= TOUCH_NAV4_SYNC_MAX_X) {
            if (Queue.getQueueIds().empty()) return BR_NONE;
            BarcodePlaylist pl;
            pl.name = "Queue #" + String(pls.size() + 1);
            pl.itemIds = Queue.getQueueIds();
            Queue.upsertPlaylist(pl);
            return BR_STAY;
        }
        if ((_page + 1) < totalPages) {
            _page++;
            return BR_STAY;
        }
        return BR_NONE;
    }

    const int row = (py - UI_BR_LIST_Y) / UI_BR_ROW_STEP;
    const size_t idx = _page * UI_BR_ITEMS_PER_PAGE + static_cast<size_t>(row);
    if (row < 0 || row >= UI_BR_ITEMS_PER_PAGE || idx >= pls.size()) return BR_STAY;

    const String id = pls[idx].id;
    if (px < UI_BR_P_ADD_MIN_X) {
        _confirmDeleteIdx = -1;
        Queue.loadPlaylistToQueue(id, false);
        return BR_CLOSE_SHOW_BARCODE;
    }
    if (px <= UI_BR_P_ADD_MAX_X) {
        _confirmDeleteIdx = -1;
        Queue.loadPlaylistToQueue(id, true);
    } else if (px >= UI_BR_P_EDIT_MIN_X && px <= UI_BR_P_EDIT_MAX_X) {
        _confirmDeleteIdx = -1;
        _targetId = id;
        return BR_EDIT_PLAYLIST;
    } else if (px >= UI_BR_P_DEL_MIN_X && px <= UI_BR_P_DEL_MAX_X) {
        if (_confirmDeleteIdx == row) {
            Queue.deletePlaylist(id);
            _confirmDeleteIdx = -1;
            if (_page > 0 && _page * UI_BR_ITEMS_PER_PAGE >= Queue.getPlaylists().size()) _page--;
        } else {
            _confirmDeleteIdx = row;
        }
    }
    return BR_STAY;
}

BrowserResult BrowserController::handleSettingsTap(int16_t px, int16_t py, bool &sleepEnabled, bool &autoDimEnabled, bool &s3WakeEnabled, bool wokeAutoDim) {
    if (py >= TOUCH_ZONE_NAV_MIN_Y) {
        _confirmResetCounters = false;
        _confirmImportMode = 0;
        _statusNotice = "";
        if (px < UI_SET_FOOT_AP_X) return BR_ENTER_BLE;
        if (px < UI_SET_FOOT_LAN_X) return BR_ENTER_AP;
        if (px < UI_SET_FOOT_WIFI_X) return BR_ENTER_LAN;
        if (px < UI_SET_FOOT_REBOOT_X) return BR_OPEN_WIFI_PICKER;
        return BR_REBOOT;
    }

    auto persistLight = []() {
        uint8_t presets[LIGHT_PRESET_COUNT];
        for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) presets[i] = Power.getLightPreset(i);
        Storage.saveLightPresets(presets);
        Storage.saveLightSlot(Power.getActiveLightSlot());
        Storage.saveFrontlight(Power.getFrontlight());
    };

    if (py >= (UI_SET_SLOT_Y - 6) && py <= (UI_SET_SLOT_Y + UI_SET_SLOT_H + 6)) {
        _confirmResetCounters = false;
        _confirmImportMode = 0;
        _statusNotice = "";
        if (px >= UI_SET_SLOT0_X && px <= UI_SET_SLOT0_X + UI_SET_SLOT0_W) Power.selectLightSlot(0);
        else if (px >= UI_SET_SLOT1_X && px <= UI_SET_SLOT1_X + UI_SET_SLOT1_W) Power.selectLightSlot(1);
        else if (px >= UI_SET_SLOT2_X && px <= UI_SET_SLOT2_X + UI_SET_SLOT2_W) Power.selectLightSlot(2);
        else if (px >= UI_SET_SLOT3_X && px <= UI_SET_SLOT3_X + UI_SET_SLOT3_W) Power.selectLightSlot(3);
        persistLight();
        return BR_STAY;
    }

    if (py >= (UI_SET_BAR_Y - 12) && py <= (UI_SET_BAR_Y + UI_SET_BAR_H + 12) &&
        px >= (UI_SET_BAR_X - 10) && px <= (UI_SET_BAR_X + UI_SET_BAR_W + 10)) {
        _confirmResetCounters = false;
        _confirmImportMode = 0;
        _statusNotice = "";
        const int segW = UI_SET_BAR_W / UI_SET_BAR_STEPS;
        const int step = constrain((px - UI_SET_BAR_X + segW / 2) / segW, 0, UI_SET_BAR_STEPS);
        const uint8_t pct = static_cast<uint8_t>(step * FRONTLIGHT_STEP_PCT);
        if (pct == 0) Power.selectLightSlot(0);
        else {
            const uint8_t slot = (Power.getActiveLightSlot() > 0) ? Power.getActiveLightSlot() : 1;
            Power.setLightPreset(slot - 1, pct);
            Power.selectLightSlot(slot);
        }
        persistLight();
        return BR_STAY;
    }

    if (py >= (UI_SET_STEP_BTN_Y - 6) && py <= (UI_SET_STEP_BTN_Y + UI_SET_STEP_BTN_H + 6)) {
        _confirmResetCounters = false;
        _confirmImportMode = 0;
        _statusNotice = "";
        const uint8_t curSlot = Power.getActiveLightSlot();
        if (px >= UI_SET_BTN_DEC_X && px <= UI_SET_BTN_DEC_X + UI_SET_BTN_DEC_W) {
            if (wokeAutoDim) return BR_NONE;
            if (curSlot == 0) {
                Power.restoreLastFrontlight();
            } else {
                Power.setLightPreset(curSlot - 1, max<int>(FRONTLIGHT_STEP_PCT, Power.getLightPreset(curSlot - 1) - FRONTLIGHT_STEP_PCT));
            }
        } else if (px >= UI_SET_BTN_INC_X && px <= UI_SET_BTN_INC_X + UI_SET_BTN_INC_W) {
            if (wokeAutoDim) return BR_NONE;
            if (curSlot == 0) {
                Power.restoreLastFrontlight();
            } else {
                Power.setLightPreset(curSlot - 1, min<int>(100, Power.getLightPreset(curSlot - 1) + FRONTLIGHT_STEP_PCT));
            }
        } else if (px >= UI_SET_BTN_MAX_X && px <= UI_SET_BTN_MAX_X + UI_SET_BTN_MAX_W) {
            const uint8_t slot = (curSlot > 0) ? curSlot : LIGHT_PRESET_COUNT;
            Power.setLightPreset(slot - 1, 100);
            Power.selectLightSlot(slot);
        } else if (px >= UI_SET_BTN_RST_X && px <= UI_SET_BTN_RST_X + UI_SET_BTN_RST_W) {
            Power.resetLightPresets();
        }
        persistLight();
        return BR_STAY;
    }

    if (py >= UI_SET_SLEEP_BOX_Y && py <= UI_SET_SLEEP_BOX_Y + UI_SET_SLEEP_BOX_H) {
        _confirmImportMode = 0;
        _statusNotice = "";
        if (px < UI_SET_AUTODIM_BTN_X) {
            _confirmResetCounters = false;
            sleepEnabled = !sleepEnabled;
            Storage.saveSleepEnabled(sleepEnabled);
        } else if (px < UI_SET_S3W_BTN_X) {
            _confirmResetCounters = false;
            autoDimEnabled = !autoDimEnabled;
            Storage.saveAutoDimEnabled(autoDimEnabled);
            if (!autoDimEnabled) Power.wakeAutoDim();
        } else if (px < UI_SET_RSTCNT_BTN_X) {
            _confirmResetCounters = false;
            s3WakeEnabled = !s3WakeEnabled;
            Storage.saveS3WakeEnabled(s3WakeEnabled);
        } else if (_confirmResetCounters) {
            Queue.resetAllCounts();
            _confirmResetCounters = false;
        } else {
            _confirmResetCounters = true;
        }
        return BR_STAY;
    }

    _confirmResetCounters = false;
    if (py >= UI_SET_INFO_BOX_Y && py <= UI_SET_INFO_BOX_Y + UI_SET_INFO_BOX_H) {
        const String storLabel = Storage.storageLabel();
        if (px >= UI_SET_EXPORT_BTN_X && px <= UI_SET_EXPORT_BTN_X + UI_SET_EXPORT_BTN_W) {
            if (!Storage.isMounted()) return BR_NONE;
            _confirmImportMode = 0;
            const bool ok = Storage.exportBackupToFile(Queue.exportJson(), true);
            _statusNotice = ok ? ("Exported backup to " + storLabel) : "Export failed";
            return BR_STAY;
        }
        if (px >= UI_SET_MERGE_BTN_X && px <= UI_SET_MERGE_BTN_X + UI_SET_MERGE_BTN_W) {
            if (!Storage.hasBackupFile()) return BR_NONE;
            if (_confirmImportMode == 1) {
                String raw;
                if (Storage.readBackupFromFile(raw) && Queue.importJson(raw, true)) {
                    _confirmImportMode = 0;
                    _statusNotice = "Merged backup from " + storLabel;
                    return BR_STAY;
                }
                _confirmImportMode = 0;
                _statusNotice = "Merge failed";
                return BR_STAY;
            }
            _confirmImportMode = 1;
            _statusNotice = "Tap Merge again to append";
            return BR_STAY;
        }
        if (px >= UI_SET_IMPORT_BTN_X && px <= UI_SET_IMPORT_BTN_X + UI_SET_IMPORT_BTN_W) {
            if (!Storage.hasBackupFile()) return BR_NONE;
            if (_confirmImportMode == 2) {
                String raw;
                if (Storage.readBackupFromFile(raw) && Queue.importJson(raw, false)) {
                    Storage.importSettingsFromBackupJson(raw);
                    sleepEnabled = Storage.loadSleepEnabled();
                    autoDimEnabled = Storage.loadAutoDimEnabled();
                    s3WakeEnabled = Storage.loadS3WakeEnabled();
                    _confirmImportMode = 0;
                    _statusNotice = "Restored backup from " + storLabel;
                    return BR_SETTINGS_RESTORED;
                }
                _confirmImportMode = 0;
                _statusNotice = "Import failed";
                return BR_STAY;
            }
            _confirmImportMode = 2;
            _statusNotice = "Tap Repl again to overwrite";
            return BR_STAY;
        }
    }
    _confirmImportMode = 0;
    _statusNotice = "";
    return BR_STAY;
}
