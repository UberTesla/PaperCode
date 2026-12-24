#include "display_manager.h"
#include "display_internal.h"
#include "device_identity.h"
#include "../config/app_config.h"
#include "../config/ui_config.h"
#include "../core/queue_manager.h"

namespace {

String clipText(DisplayHal *hal, const String &s, int32_t maxW) {
    String out = s;
    hal->setFont(HAL_FONT_12x16);
    int32_t textW = 0;
    int32_t textH = 0;
    hal->measureText(out.c_str(), textW, textH);
    while (textW > maxW && out.length() > 4) {
        out = out.substring(0, out.length() - 4) + "...";
        hal->measureText(out.c_str(), textW, textH);
    }
    return out;
}

void drawListFooter(DisplayHal *hal, size_t page, size_t totalItems, const String &midLabel, bool midDisabled = false) {
    const size_t totalPages = max<size_t>(1, (totalItems + UI_BR_ITEMS_PER_PAGE - 1) / UI_BR_ITEMS_PER_PAGE);
    hal->drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, HAL_COLOR_BLACK);
    hal->fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, HAL_COLOR_WHITE);

    char prevLbl[24];
    snprintf(prevLbl, sizeof(prevLbl), "< Page (%u/%u)", static_cast<unsigned int>(page + 1), static_cast<unsigned int>(totalPages));
    displayDrawButton(hal, UI_NAV_PREV_X, UI_NAV_BTN_Y, UI_NAV_PREV_W, UI_NAV_BTN_H, prevLbl, false, page == 0);
    displayDrawButton(hal, UI_NAV_MENU_X, UI_NAV_BTN_Y, UI_NAV_MENU_W, UI_NAV_BTN_H, midLabel, false, midDisabled);
    displayDrawButton(hal, UI_NAV_NEXT_X, UI_NAV_BTN_Y, UI_NAV_NEXT_W, UI_NAV_BTN_H, "Page >", false, (page + 1) >= totalPages);
}

void drawQueueTab(DisplayHal *hal, const BrowserViewState &view) {
    const size_t total = Queue.count();
    const int activeIdx = Queue.getActiveIndex();
    if (total == 0) {
        hal->setFont(HAL_FONT_12x16);
        hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
        hal->drawString("Active Queue is empty. Open Library or Playlists tab.", 150, 230);
        drawListFooter(hal, 0, 0, "Clear Queue", true);
        return;
    }

    for (size_t r = 0; r < UI_BR_ITEMS_PER_PAGE; r++) {
        const size_t idx = view.page * UI_BR_ITEMS_PER_PAGE + r;
        if (idx >= total) break;
        const BarcodeItem item = Queue.getItem(idx);
        const bool isActive = (static_cast<int>(idx) == activeIdx);
        const int32_t ry = UI_BR_LIST_Y + static_cast<int32_t>(r) * UI_BR_ROW_STEP;

        hal->drawRect(UI_BR_ROW_X, ry, UI_BR_ROW_W, UI_BR_ROW_H, HAL_COLOR_BLACK);
        if (isActive) hal->fillRect(UI_BR_ROW_X + 2, ry + 2, 8, UI_BR_ROW_H - 4, HAL_COLOR_BLACK);

        String title = String(idx + 1) + ". " + (item.title.length() > 0 ? item.title : "Barcode");
        if (item.count > 0) title += " (#" + String(item.count) + ")";
        hal->setFont(HAL_FONT_12x16);
        hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
        hal->drawString(clipText(hal, title, 520).c_str(), UI_BR_ROW_X + 18, ry + 14);
        hal->drawString(clipText(hal, item.code, 520).c_str(), UI_BR_ROW_X + 18, ry + 44);

        const int32_t by = ry + 15;
        displayDrawButton(hal, UI_BR_Q_UP_MIN_X, by, UI_BR_Q_UP_MAX_X - UI_BR_Q_UP_MIN_X, 48, "Up", false, idx == 0);
        displayDrawButton(hal, UI_BR_Q_DN_MIN_X, by, UI_BR_Q_DN_MAX_X - UI_BR_Q_DN_MIN_X, 48, "Dn", false, (idx + 1) >= total);
        displayDrawButton(hal, UI_BR_Q_REM_MIN_X, by, UI_BR_Q_REM_MAX_X - UI_BR_Q_REM_MIN_X, 48, "Rem", false);
    }
    drawListFooter(hal, view.page, total, "Clear Queue");
}

void drawLibraryTab(DisplayHal *hal, const BrowserViewState &view) {
    const std::vector<BarcodeItem> lib = Queue.getVisibleLibrary();
    if (lib.empty()) {
        hal->setFont(HAL_FONT_12x16);
        hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
        hal->drawString("Library is empty. Tap '+ New Barcode' below to create one.", 120, 230);
        drawListFooter(hal, 0, 0, "+ New Barcode");
        return;
    }

    for (size_t r = 0; r < UI_BR_ITEMS_PER_PAGE; r++) {
        const size_t idx = view.page * UI_BR_ITEMS_PER_PAGE + r;
        if (idx >= lib.size()) break;
        const BarcodeItem &item = lib[idx];
        const int32_t ry = UI_BR_LIST_Y + static_cast<int32_t>(r) * UI_BR_ROW_STEP;

        hal->drawRect(UI_BR_ROW_X, ry, UI_BR_ROW_W, UI_BR_ROW_H, HAL_COLOR_BLACK);
        String title = (item.title.length() > 0 ? item.title : "Barcode") + " [" + item.type + "]";
        if (item.count > 0) title += " #" + String(item.count);
        hal->setFont(HAL_FONT_12x16);
        hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
        hal->drawString(clipText(hal, title, 485).c_str(), UI_BR_ROW_X + 16, ry + 14);
        hal->drawString(clipText(hal, item.code, 485).c_str(), UI_BR_ROW_X + 16, ry + 44);

        const int32_t by = ry + 15;
        const bool confirmDel = (view.confirmDeleteIdx == static_cast<int>(r));
        displayDrawButton(hal, UI_BR_L_ADD_MIN_X, by, UI_BR_L_ADD_MAX_X - UI_BR_L_ADD_MIN_X, 48, "+ Queue", false);
        displayDrawButton(hal, UI_BR_L_EDIT_MIN_X, by, UI_BR_L_EDIT_MAX_X - UI_BR_L_EDIT_MIN_X, 48, "Edit", false);
        displayDrawButton(hal, UI_BR_L_DEL_MIN_X, by, UI_BR_L_DEL_MAX_X - UI_BR_L_DEL_MIN_X, 48, confirmDel ? "Sure?" : "Del", confirmDel);
    }
    drawListFooter(hal, view.page, lib.size(), "+ New Barcode");
}

void drawPlaylistsTab(DisplayHal *hal, const BrowserViewState &view) {
    const auto &pls = Queue.getPlaylists();
    const String activePl = Queue.getActivePlaylistId();
    if (pls.empty()) {
        hal->setFont(HAL_FONT_12x16);
        hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
        hal->drawString("No playlists yet. Tap '+ New' or 'Save Q' below.", 165, 230);
    } else {
        for (size_t r = 0; r < UI_BR_ITEMS_PER_PAGE; r++) {
            const size_t idx = view.page * UI_BR_ITEMS_PER_PAGE + r;
            if (idx >= pls.size()) break;
            const BarcodePlaylist &pl = pls[idx];
            const bool isActive = (pl.id == activePl);
            const int32_t ry = UI_BR_LIST_Y + static_cast<int32_t>(r) * UI_BR_ROW_STEP;

            hal->drawRect(UI_BR_ROW_X, ry, UI_BR_ROW_W, UI_BR_ROW_H, HAL_COLOR_BLACK);
            if (isActive) hal->fillRect(UI_BR_ROW_X + 2, ry + 2, 8, UI_BR_ROW_H - 4, HAL_COLOR_BLACK);

            hal->setFont(HAL_FONT_12x16);
            hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
            hal->drawString(clipText(hal, pl.name, 460).c_str(), UI_BR_ROW_X + 18, ry + 14);
            String sub = String(pl.itemIds.size()) + " barcode(s)" + (isActive ? " (Active)" : "");
            hal->drawString(sub.c_str(), UI_BR_ROW_X + 18, ry + 44);

            const int32_t by = ry + 15;
            const bool confirmDel = (view.confirmDeleteIdx == static_cast<int>(r));
            displayDrawButton(hal, UI_BR_P_LOAD_MIN_X, by, UI_BR_P_LOAD_MAX_X - UI_BR_P_LOAD_MIN_X, 48, "Load", isActive);
            displayDrawButton(hal, UI_BR_P_ADD_MIN_X, by, UI_BR_P_ADD_MAX_X - UI_BR_P_ADD_MIN_X, 48, "+Add", false);
            displayDrawButton(hal, UI_BR_P_EDIT_MIN_X, by, UI_BR_P_EDIT_MAX_X - UI_BR_P_EDIT_MIN_X, 48, "Edit", false);
            displayDrawButton(hal, UI_BR_P_DEL_MIN_X, by, UI_BR_P_DEL_MAX_X - UI_BR_P_DEL_MIN_X, 48, confirmDel ? "Sure?" : "Del", confirmDel);
        }
    }

    const size_t totalPages = max<size_t>(1, (pls.size() + UI_BR_ITEMS_PER_PAGE - 1) / UI_BR_ITEMS_PER_PAGE);
    char pgLbl[20];
    snprintf(pgLbl, sizeof(pgLbl), "< %u/%u", static_cast<unsigned int>(view.page + 1), static_cast<unsigned int>(totalPages));
    hal->drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, HAL_COLOR_BLACK);
    hal->fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, HAL_COLOR_WHITE);
    displayDrawButton(hal, UI_NAV4_PREV_X, UI_NAV_BTN_Y, UI_NAV4_PREV_W, UI_NAV_BTN_H, pgLbl, false, view.page == 0);
    displayDrawButton(hal, UI_NAV4_LIB_X, UI_NAV_BTN_Y, UI_NAV4_LIB_W, UI_NAV_BTN_H, "+ New Playlist", false);
    displayDrawButton(hal, UI_NAV4_SYNC_X, UI_NAV_BTN_Y, UI_NAV4_SYNC_W, UI_NAV_BTN_H, "Save Q as PL", false, Queue.count() == 0);
    displayDrawButton(hal, UI_NAV4_NEXT_X, UI_NAV_BTN_Y, UI_NAV4_NEXT_W, UI_NAV_BTN_H, "Page >", false, (view.page + 1) >= totalPages);
}

void drawSettingsTab(DisplayHal *hal, const BrowserViewState &view) {
    hal->drawRect(UI_BR_ROW_X, UI_SET_LIGHT_BOX_Y, UI_BR_ROW_W, UI_SET_LIGHT_BOX_H, HAL_COLOR_BLACK);

    char s1[20], s2[20], s3[20];
    snprintf(s1, sizeof(s1), "1:Low %u%%", static_cast<unsigned int>(view.lightPresets[0]));
    snprintf(s2, sizeof(s2), "2:Med %u%%", static_cast<unsigned int>(view.lightPresets[1]));
    snprintf(s3, sizeof(s3), "3:Hi %u%%", static_cast<unsigned int>(view.lightPresets[2]));
    displayDrawButton(hal, UI_SET_SLOT0_X, UI_SET_SLOT_Y, UI_SET_SLOT0_W, UI_SET_SLOT_H, "Off (0%)", view.lightSlot == 0);
    displayDrawButton(hal, UI_SET_SLOT1_X, UI_SET_SLOT_Y, UI_SET_SLOT1_W, UI_SET_SLOT_H, s1, view.lightSlot == 1);
    displayDrawButton(hal, UI_SET_SLOT2_X, UI_SET_SLOT_Y, UI_SET_SLOT2_W, UI_SET_SLOT_H, s2, view.lightSlot == 2);
    displayDrawButton(hal, UI_SET_SLOT3_X, UI_SET_SLOT_Y, UI_SET_SLOT3_W, UI_SET_SLOT_H, s3, view.lightSlot == 3);

    const int activeSegs = view.lightPct / FRONTLIGHT_STEP_PCT;
    const int segW = UI_SET_BAR_W / UI_SET_BAR_STEPS;
    for (int s = 0; s < UI_SET_BAR_STEPS; s++) {
        const int32_t sx = UI_SET_BAR_X + s * segW;
        if (s < activeSegs) hal->fillRect(sx, UI_SET_BAR_Y, segW - 4, UI_SET_BAR_H, HAL_COLOR_BLACK);
        else hal->drawRect(sx, UI_SET_BAR_Y, segW - 4, UI_SET_BAR_H, HAL_COLOR_BLACK);
    }

    displayDrawButton(hal, UI_SET_BTN_DEC_X, UI_SET_STEP_BTN_Y, UI_SET_BTN_DEC_W, UI_SET_STEP_BTN_H, "- 5%", false);
    displayDrawButton(hal, UI_SET_BTN_INC_X, UI_SET_STEP_BTN_Y, UI_SET_BTN_INC_W, UI_SET_STEP_BTN_H, "+ 5%", false);
    displayDrawButton(hal, UI_SET_BTN_MAX_X, UI_SET_STEP_BTN_Y, UI_SET_BTN_MAX_W, UI_SET_STEP_BTN_H, "100%", view.lightPct == 100);
    displayDrawButton(hal, UI_SET_BTN_RST_X, UI_SET_STEP_BTN_Y, UI_SET_BTN_RST_W, UI_SET_STEP_BTN_H, "Defaults", false);

    hal->drawRect(UI_BR_ROW_X, UI_SET_SLEEP_BOX_Y, UI_BR_ROW_W, UI_SET_SLEEP_BOX_H, HAL_COLOR_BLACK);
    displayDrawButton(hal, UI_SET_AUTO_BTN_X, UI_SET_SLEEP_BTN_Y, UI_SET_AUTO_BTN_W, UI_SET_SLEEP_BTN_H,
                      view.sleepEnabled ? "Sleep 3m: ON" : "Sleep 3m: OFF", !view.sleepEnabled);
    displayDrawButton(hal, UI_SET_AUTODIM_BTN_X, UI_SET_SLEEP_BTN_Y, UI_SET_AUTODIM_BTN_W, UI_SET_SLEEP_BTN_H,
                      view.autoDimEnabled ? "AutoDim: ON" : "AutoDim: OFF", !view.autoDimEnabled);
    displayDrawButton(hal, UI_SET_S3W_BTN_X, UI_SET_SLEEP_BTN_Y, UI_SET_S3W_BTN_W, UI_SET_SLEEP_BTN_H,
                      view.s3WakeEnabled ? "S3 Wake: Light" : "S3 Wake: Deep", view.s3WakeEnabled);
    displayDrawButton(hal, UI_SET_RSTCNT_BTN_X, UI_SET_SLEEP_BTN_Y, UI_SET_RSTCNT_BTN_W, UI_SET_SLEEP_BTN_H,
                      view.confirmResetCounters ? "Sure? Reset" : "Reset Counts", view.confirmResetCounters);

    hal->drawRect(UI_BR_ROW_X, UI_SET_INFO_BOX_Y, UI_BR_ROW_W, UI_SET_INFO_BOX_H, HAL_COLOR_BLACK);
    hal->setFont(HAL_FONT_12x16);
    hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
    String idLine = view.statusNotice.length() > 0
                        ? view.statusNotice
                        : ("v" APP_VERSION " | " + DeviceIdentity::getBleDeviceName() + " | " + view.storageLabel);
    String pwrLine = "BLE: " + DeviceIdentity::getBleMac() + " | " + Power.formatBatteryText(view.power);
    hal->drawString(clipText(hal, idLine, UI_SET_INFO_TEXT_MAX_W).c_str(), UI_SET_BAR_X, UI_SET_INFO_BOX_Y + 14);
    hal->drawString(clipText(hal, pwrLine, UI_SET_INFO_TEXT_MAX_W).c_str(), UI_SET_BAR_X, UI_SET_INFO_BOX_Y + 46);
    const String storTag = (view.storageLabel == "SD") ? "SD" : "FS";
    displayDrawButton(hal, UI_SET_EXPORT_BTN_X, UI_SET_XFER_BTN_Y, UI_SET_EXPORT_BTN_W, UI_SET_XFER_BTN_H,
                      "Export " + storTag, false, !view.storageMounted);
    displayDrawButton(hal, UI_SET_MERGE_BTN_X, UI_SET_XFER_BTN_Y, UI_SET_MERGE_BTN_W, UI_SET_XFER_BTN_H,
                      view.confirmImportMode == 1 ? "Sure? Mrg" : ("Merge " + storTag),
                      view.confirmImportMode == 1, !view.hasBackupFile);
    displayDrawButton(hal, UI_SET_IMPORT_BTN_X, UI_SET_XFER_BTN_Y, UI_SET_IMPORT_BTN_W, UI_SET_XFER_BTN_H,
                      view.confirmImportMode == 2 ? "Sure? Rpl" : ("Repl " + storTag),
                      view.confirmImportMode == 2, !view.hasBackupFile);

    hal->drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, HAL_COLOR_BLACK);
    hal->fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, HAL_COLOR_WHITE);
    displayDrawButton(hal, UI_SET_FOOT_BLE_X, UI_NAV_BTN_Y, UI_SET_FOOT_BLE_W, UI_NAV_BTN_H, "BLE Sync", false);
    displayDrawButton(hal, UI_SET_FOOT_AP_X, UI_NAV_BTN_Y, UI_SET_FOOT_AP_W, UI_NAV_BTN_H, "Offline AP", false);
    displayDrawButton(hal, UI_SET_FOOT_LAN_X, UI_NAV_BTN_Y, UI_SET_FOOT_LAN_W, UI_NAV_BTN_H, "Wi-Fi LAN", false);
    displayDrawButton(hal, UI_SET_FOOT_WIFI_X, UI_NAV_BTN_Y, UI_SET_FOOT_WIFI_W, UI_NAV_BTN_H, "Wi-Fi List", false);
    displayDrawButton(hal, UI_SET_FOOT_REBOOT_X, UI_NAV_BTN_Y, UI_SET_FOOT_REBOOT_W, UI_NAV_BTN_H, "M5Boot", false);
}

}  // namespace

void DisplayManager::showBrowser(const BrowserViewState &view) {
    if (!_initialized) return;
    DisplayHal *hal = displayGetHal();
    hal->fillScreen(HAL_COLOR_WHITE);

    const char *labels[UI_BR_TAB_COUNT] = {"Queue", "Library", "Playlists", "Settings", "X Close"};
    for (int i = 0; i < UI_BR_TAB_COUNT; i++) {
        const int32_t tx = UI_BR_TAB_BOUNDS[i];
        const int32_t tw = UI_BR_TAB_BOUNDS[i + 1] - tx;
        const bool active = (i < 4 && static_cast<int>(view.tab) == i);
        displayDrawButton(hal, tx, 0, tw, UI_BR_TAB_H, labels[i], active);
    }

    if (view.tab == TAB_QUEUE) drawQueueTab(hal, view);
    else if (view.tab == TAB_LIBRARY) drawLibraryTab(hal, view);
    else if (view.tab == TAB_PLAYLISTS) drawPlaylistsTab(hal, view);
    else drawSettingsTab(hal, view);

    updateScreen(false);
}
