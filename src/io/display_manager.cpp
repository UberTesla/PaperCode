#include "display_manager.h"
#include "display_internal.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"
#include "../config/roboto_black_32.h"
#include "../core/barcode_engine.h"

DisplayManager Display;
static FASTEPD epaper;

FASTEPD *displayGetEpd() {
    return &epaper;
}

void displayRectCallback(int32_t x, int32_t y, int32_t w, int32_t h, bool black, void *ctx) {
    FASTEPD *epd = static_cast<FASTEPD *>(ctx);
    epd->fillRect(x, y, w, h, black ? BBEP_BLACK : BBEP_WHITE);
}

DisplayManager::DisplayManager() : _initialized(false) {}

bool DisplayManager::begin() {
    int rc = epaper.initPanel(EPD_PANEL_TYPE, EPD_BUS_SPEED_HZ);
    if (rc != BBEP_SUCCESS) {
        Serial.printf("[DISPLAY] FastEPD initPanel failed (rc=%d)\n", rc);
        return false;
    }

    rc = epaper.setPanelSize(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if (rc != BBEP_SUCCESS) {
        Serial.printf("[DISPLAY] FastEPD setPanelSize failed (rc=%d)\n", rc);
        return false;
    }

    // Restore PCA9535 IO1_2 (pin 10) to INPUT for the physical S3 button
    epaper.ioPinMode(PIN_PCA_BTN_S3, INPUT);
    Serial.printf("[DISPLAY] PCA9535 S3 (IO1_2) idle level: %u\n", epaper.ioRead(PIN_PCA_BTN_S3));

    epaper.setMode(BB_MODE_1BPP);
    rc = epaper.clearWhite(false);
    if (rc != BBEP_SUCCESS) {
        Serial.printf("[DISPLAY] Warning: clearWhite returned rc=%d\n", rc);
    }

    _initialized = true;
    Serial.println("[DISPLAY] FastEPD T5-S3-Pro (960x540) initialized.");
    return true;
}

void DisplayManager::powerOff() {
    if (!_initialized) return;
    epaper.einkPower(0);
    epaper.deInit();
}

bool DisplayManager::readExpanderButtonS3() {
    if (!_initialized) return false;
    return (epaper.ioRead(PIN_PCA_BTN_S3) == 0);
}

void DisplayManager::drawCenteredText(
    const String &text,
    int32_t y,
    int32_t minX,
    int32_t maxX,
    bool titleFont,
    uint8_t color
) {
    if (text.length() == 0 || !_initialized) return;

    String renderText = text;
    int32_t drawY = y;
    const int32_t maxWidth = maxX - minX;

    if (titleFont) {
        epaper.setFont(Roboto_Black_32);
        BB_RECT rect = {0, 0, 0, 0};
        epaper.getStringBox(renderText.c_str(), &rect);
        if (rect.w > maxWidth) {
            epaper.setFont(FONT_12x16);
            drawY = y - 24;
        }
    } else {
        epaper.setFont(FONT_12x16);
    }

    BB_RECT rect = {0, 0, 0, 0};
    epaper.getStringBox(renderText.c_str(), &rect);
    while (rect.w > maxWidth && renderText.length() > 4) {
        renderText = renderText.substring(0, renderText.length() - 4) + "...";
        epaper.getStringBox(renderText.c_str(), &rect);
    }

    int32_t startX = minX + (maxWidth - rect.w) / 2;
    if (startX < minX) startX = minX;

    epaper.setTextColor(color, BBEP_TRANSPARENT);
    epaper.drawString(renderText.c_str(), startX, drawY);
}

void DisplayManager::drawPill(int32_t x, int32_t y, int32_t w, int32_t h, const String &label, bool inverted) {
    if (inverted) {
        epaper.fillRect(x, y, w, h, BBEP_BLACK);
    } else {
        epaper.fillRect(x, y, w, h, BBEP_WHITE);
        epaper.drawRect(x, y, w, h, BBEP_BLACK);
    }
    drawCenteredText(label, y + 8, x + 4, x + w - 4, false, inverted ? BBEP_WHITE : BBEP_BLACK);
}

void DisplayManager::drawBatteryAndCharge(const PowerStatus &ps) {
    // Draw lightning bolt icon in gap before battery when actively charging
    if (ps.chargeState == CHARGE_CHARGING) {
        const int32_t bx = UI_BATT_ICON_X - 13;
        const int32_t by = UI_BATT_ICON_Y;
        epaper.fillRect(bx + 4, by + 1, 4, 3, BBEP_BLACK);
        epaper.fillRect(bx + 2, by + 4, 5, 3, BBEP_BLACK);
        epaper.fillRect(bx + 1, by + 7, 8, 2, BBEP_BLACK);
        epaper.fillRect(bx + 4, by + 9, 5, 3, BBEP_BLACK);
        epaper.fillRect(bx + 3, by + 12, 4, 3, BBEP_BLACK);
    }

    epaper.drawRect(UI_BATT_ICON_X, UI_BATT_ICON_Y, UI_BATT_ICON_W, UI_BATT_ICON_H, BBEP_BLACK);
    epaper.fillRect(UI_BATT_ICON_X + UI_BATT_ICON_W, UI_BATT_ICON_Y + 4, 3, 8, BBEP_BLACK);
    const int fillW = ps.hasBattery ? map(ps.percent, 0, 100, 0, UI_BATT_ICON_W - 6) : (UI_BATT_ICON_W - 6);
    if (fillW > 0) {
        epaper.fillRect(UI_BATT_ICON_X + 3, UI_BATT_ICON_Y + 3, fillW, UI_BATT_ICON_H - 6, BBEP_BLACK);
    }

    char battStr[24];
    if (!ps.hasBattery) {
        snprintf(battStr, sizeof(battStr), (ps.chargeState == CHARGE_CHARGING) ? "CHG USB" : "USB PWR");
    } else if (ps.chargeState == CHARGE_CHARGING) {
        snprintf(battStr, sizeof(battStr), "CHG %d%%", ps.percent);
    } else if (ps.chargeState == CHARGE_FULL) {
        snprintf(battStr, sizeof(battStr), "FULL %d%%", ps.percent);
    } else {
        snprintf(battStr, sizeof(battStr), "%d%% %.1fV", ps.percent, ps.voltageV);
    }

    epaper.setFont(FONT_12x16);
    epaper.setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);
    epaper.drawString(battStr, UI_BATT_TEXT_X, UI_STATUS_TEXT_Y);
}

void DisplayManager::drawStatusBar(const StatusBarContext &ctx) {
    epaper.fillRect(0, 0, DISPLAY_WIDTH, UI_STATUS_BAR_H, BBEP_WHITE);
    epaper.drawLine(0, UI_STATUS_BAR_H, DISPLAY_WIDTH - 1, UI_STATUS_BAR_H, BBEP_BLACK);

    epaper.setFont(FONT_12x16);
    epaper.setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);

    char badge[24];
    const unsigned int cur = (ctx.total == 0) ? 0U : static_cast<unsigned int>(ctx.index + 1);
    snprintf(badge, sizeof(badge), "[%u/%u]", cur, static_cast<unsigned int>(ctx.total));
    epaper.drawString(badge, UI_BADGE_X, UI_STATUS_TEXT_Y);

    if (ctx.connBadge.length() > 0) {
        drawPill(UI_CONN_MIN_X, UI_PILL_Y, UI_CONN_MAX_X - UI_CONN_MIN_X, UI_PILL_H, ctx.connBadge, ctx.connInverted);
    } else {
        String storText = ctx.isSD ? "SD" : "FLASH";
        if (ctx.playlistName.length() > 0) {
            storText += " | " + ctx.playlistName;
        }
        drawCenteredText(storText, UI_STATUS_TEXT_Y, UI_CONN_MIN_X, UI_CONN_MAX_X, false, BBEP_BLACK);
    }

    char lightStr[16];
    if (ctx.frontlight == 0) {
        snprintf(lightStr, sizeof(lightStr), "LT:OFF");
    } else {
        int pct = (static_cast<int>(ctx.frontlight) * 100 + 127) / 255;
        snprintf(lightStr, sizeof(lightStr), "LT:%d%%", pct);
    }
    drawPill(UI_LIGHT_X, UI_PILL_Y, UI_LIGHT_W, UI_PILL_H, lightStr, ctx.frontlight > 0);

    if (ctx.sleeping) {
        drawPill(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, "SLEEPING", true);
    } else if (ctx.sleepEnabled) {
        drawPill(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, "SLP:ON", false);
    } else {
        drawPill(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, "NO SLEEP", false);
    }

    drawBatteryAndCharge(ctx.power);
}

void DisplayManager::drawNavigationBar() {
    epaper.drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, BBEP_BLACK);
    epaper.fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, BBEP_WHITE);

    epaper.drawRect(UI_NAV_PREV_X, UI_NAV_BTN_Y, UI_NAV_PREV_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("< Prev (Tap)", UI_NAV_TEXT_Y, UI_NAV_PREV_X, UI_NAV_PREV_X + UI_NAV_PREV_W, false, BBEP_BLACK);

    epaper.drawRect(UI_NAV_MENU_X, UI_NAV_BTN_Y, UI_NAV_MENU_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("Sync (2x S3)", UI_NAV_TEXT_Y, UI_NAV_MENU_X, UI_NAV_MENU_X + UI_NAV_MENU_W, false, BBEP_BLACK);

    epaper.drawRect(UI_NAV_NEXT_X, UI_NAV_BTN_Y, UI_NAV_NEXT_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("Next > (S3)", UI_NAV_TEXT_Y, UI_NAV_NEXT_X, UI_NAV_NEXT_X + UI_NAV_NEXT_W, false, BBEP_BLACK);
}

void DisplayManager::drawSyncFooter(const String &centerLabel) {
    epaper.drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, BBEP_BLACK);
    epaper.fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, BBEP_WHITE);

    epaper.drawRect(UI_NAV_PREV_X, UI_NAV_BTN_Y, UI_NAV_PREV_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("< Exit (S3)", UI_NAV_TEXT_Y, UI_NAV_PREV_X, UI_NAV_PREV_X + UI_NAV_PREV_W, false, BBEP_BLACK);

    epaper.drawRect(UI_NAV_MENU_X, UI_NAV_BTN_Y, UI_NAV_MENU_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText(centerLabel, UI_NAV_TEXT_Y, UI_NAV_MENU_X, UI_NAV_MENU_X + UI_NAV_MENU_W, false, BBEP_BLACK);

    epaper.drawRect(UI_NAV_NEXT_X, UI_NAV_BTN_Y, UI_NAV_NEXT_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("Exit >", UI_NAV_TEXT_Y, UI_NAV_NEXT_X, UI_NAV_NEXT_X + UI_NAV_NEXT_W, false, BBEP_BLACK);
}

void DisplayManager::showBarcode(const BarcodeItem &item, const StatusBarContext &status) {
    if (!_initialized) return;

    epaper.fillScreen(BBEP_WHITE);
    drawStatusBar(status);

    String titleText = item.title.length() > 0 ? item.title : "Barcode";
    drawCenteredText(titleText, UI_TITLE_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, true, BBEP_BLACK);

    BarcodeFormat fmt = item.getFormat();
    if (fmt == BARCODE_AUTO) {
        fmt = BarcodeEngine::detectFormat(item.code);
    }

    if (fmt == BARCODE_QR) {
        BarcodeEngine::renderQRCode(
            item.code,
            (DISPLAY_WIDTH - UI_QR_SIZE) / 2, UI_QR_Y, UI_QR_SIZE, UI_QR_SIZE,
            displayRectCallback, &epaper
        );
    } else {
        BarcodeEngine::renderCode128(
            item.code,
            UI_1D_X, UI_1D_Y, UI_1D_W, UI_1D_H,
            displayRectCallback, &epaper
        );
    }

    String displayCode = item.code;
    if (fmt == BARCODE_CODE128 && displayCode.length() < 24) {
        String spaced;
        for (size_t i = 0; i < displayCode.length(); i++) {
            spaced += displayCode.charAt(i);
            if (i + 1 < displayCode.length()) spaced += ' ';
        }
        displayCode = spaced;
    } else if (displayCode.length() > 60) {
        displayCode = displayCode.substring(0, 57) + "...";
    }
    drawCenteredText(displayCode, UI_CODE_TEXT_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);

    if (item.notes.length() > 0) {
        String sub = item.notes;
        if (sub.length() > 64) sub = sub.substring(0, 61) + "...";
        drawCenteredText(sub, UI_NOTES_TEXT_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);
    }

    drawNavigationBar();
    updateScreen();
}

void DisplayManager::showMessage(const String &title, const String &message) {
    if (!_initialized) return;
    epaper.fillScreen(BBEP_WHITE);
    drawCenteredText(title, 220, UI_TITLE_MIN_X, UI_TITLE_MAX_X, true, BBEP_BLACK);
    drawCenteredText(message, 275, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);
    updateScreen();
}

void DisplayManager::showSleepBadge(const StatusBarContext &status) {
    if (!_initialized) return;
    StatusBarContext sleepingStatus = status;
    sleepingStatus.sleeping = true;
    drawStatusBar(sleepingStatus);

    epaper.drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, BBEP_BLACK);
    epaper.fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, BBEP_BLACK);
    drawCenteredText("SLEEPING - Press BOOT Button to Wake", UI_NAV_TEXT_Y, 20, DISPLAY_WIDTH - 20, false, BBEP_WHITE);
    updateScreen();
}

void DisplayManager::updateScreen() {
    if (!_initialized) return;
    epaper.fullUpdate(CLEAR_FAST, false);
}
