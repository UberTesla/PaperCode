#include "display_manager.h"
#include "display_internal.h"
#include "wifi_picker_controller.h"
#include "../config/ui_config.h"

namespace {

String clipWifiText(DisplayHal *hal, const String &s, int32_t maxW) {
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

}  // namespace

void DisplayManager::showWifiPicker(const WifiPickerViewState &view) {
    if (!_initialized) return;
    DisplayHal *hal = displayGetHal();
    hal->fillScreen(HAL_COLOR_WHITE);

    hal->fillRect(0, 0, DISPLAY_WIDTH, UI_WP_HEADER_H, HAL_COLOR_BLACK);
    const String title = (view.failedSsid.length() > 0)
                             ? ("WI-FI FAILED: " + view.failedSsid)
                             : "SELECT WI-FI NETWORK";
    drawCenteredText(title, 18, 16, UI_WP_CLOSE_X - 12, false, HAL_COLOR_WHITE);
    displayDrawButton(hal, UI_WP_CLOSE_X, 6, DISPLAY_WIDTH - UI_WP_CLOSE_X - 10, UI_WP_HEADER_H - 12, "X Cancel", false);

    const String savedLbl = "Saved (" + String(view.saved.size()) + ")";
    displayDrawButton(hal, UI_WP_TAB_SAVED_X, UI_WP_SUB_Y, UI_WP_TAB_SAVED_W, UI_WP_SUB_H,
                      savedLbl, view.tab == WPT_SAVED);
    displayDrawButton(hal, UI_WP_TAB_SCAN_X, UI_WP_SUB_Y, UI_WP_TAB_SCAN_W, UI_WP_SUB_H,
                      "Scan Nearby", view.tab == WPT_SCAN);
    displayDrawButton(hal, UI_WP_TAB_NEW_X, UI_WP_SUB_Y, UI_WP_TAB_NEW_W, UI_WP_SUB_H,
                      "+ New Wi-Fi", false);

    const size_t totalItems = (view.tab == WPT_SAVED) ? view.saved.size() : view.scanned.size();
    const size_t totalPages = max<size_t>(1, (totalItems + UI_WP_ITEMS_PER_PAGE - 1) / UI_WP_ITEMS_PER_PAGE);

    if (totalItems == 0) {
        hal->setFont(HAL_FONT_12x16);
        hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
        const String msg = (view.tab == WPT_SAVED)
                               ? "No saved Wi-Fi networks. Tap Scan Nearby or + New Wi-Fi."
                               : view.statusMsg;
        drawCenteredText(msg, 240, 24, DISPLAY_WIDTH - 24, false, HAL_COLOR_BLACK);
    } else {
        for (size_t r = 0; r < UI_WP_ITEMS_PER_PAGE; r++) {
            const size_t idx = view.page * UI_WP_ITEMS_PER_PAGE + r;
            if (idx >= totalItems) break;
            const int32_t ry = UI_WP_LIST_Y + static_cast<int32_t>(r) * UI_WP_ROW_STEP;
            hal->drawRect(20, ry, DISPLAY_WIDTH - 40, UI_WP_ROW_H, HAL_COLOR_BLACK);
            hal->setFont(HAL_FONT_12x16);
            hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);

            if (view.tab == WPT_SAVED) {
                const SavedWifiNetwork &net = view.saved[idx];
                const bool isFailed = (net.ssid == view.failedSsid);
                const bool confirmDel = (view.confirmDeleteIdx == static_cast<int>(r));
                const String line1 = String(idx + 1) + ". " + net.ssid + (isFailed ? " (Failed)" : "");
                const String line2 = (net.pass.length() > 0 ? "Tap to connect" : "Open network - tap to connect");
                hal->drawString(clipWifiText(hal, line1, UI_WP_PASS_BTN_X - 52).c_str(), 36, ry + 14);
                hal->drawString(clipWifiText(hal, line2, UI_WP_PASS_BTN_X - 52).c_str(), 36, ry + 46);
                displayDrawButton(hal, UI_WP_PASS_BTN_X, ry + 14, UI_WP_PASS_BTN_W, UI_WP_ROW_H - 28, "Edit Pass", false);
                displayDrawButton(hal, UI_WP_DEL_BTN_X, ry + 14, UI_WP_DEL_BTN_W, UI_WP_ROW_H - 28,
                                  confirmDel ? "Sure?" : "Del", confirmDel);
            } else {
                const ScannedWifiAp &ap = view.scanned[idx];
                const String line1 = ap.ssid + (ap.isSaved ? " (Saved)" : "");
                const String line2 = String(ap.rssi) + " dBm  |  " + (ap.secured ? "Secured" : "Open") +
                                     (ap.isSaved ? "  |  Tap to connect" : "  |  Tap to join");
                hal->drawString(clipWifiText(hal, line1, DISPLAY_WIDTH - 80).c_str(), 36, ry + 14);
                hal->drawString(clipWifiText(hal, line2, DISPLAY_WIDTH - 80).c_str(), 36, ry + 46);
            }
        }
    }

    char pgLbl[20];
    snprintf(pgLbl, sizeof(pgLbl), "< %u/%u", static_cast<unsigned int>(view.page + 1),
             static_cast<unsigned int>(totalPages));
    hal->drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, HAL_COLOR_BLACK);
    hal->fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, HAL_COLOR_WHITE);
    displayDrawButton(hal, UI_NAV_PREV_X, UI_NAV_BTN_Y, UI_NAV_PREV_W, UI_NAV_BTN_H, pgLbl, false, view.page == 0);
    displayDrawButton(hal, UI_NAV_MENU_X, UI_NAV_BTN_Y, UI_NAV_MENU_W, UI_NAV_BTN_H, "Use Offline AP", false);
    displayDrawButton(hal, UI_NAV_NEXT_X, UI_NAV_BTN_Y, UI_NAV_NEXT_W, UI_NAV_BTN_H, "Page >", false, (view.page + 1) >= totalPages);
    updateScreen(false);
}
