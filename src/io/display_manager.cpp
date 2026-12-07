#include "display_manager.h"
#include "display_internal.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"
#include "../config/roboto_black_32.h"
#include "../config/roboto_black_20.h"
#include "../core/barcode_engine.h"
#include <driver/gpio.h>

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

    // FastEPD's EPDIY_V7 assigns ioDCDummy = 0 (PIN_BTN_BOOT), taking over GPIO 0 as an output.
    gpio_reset_pin(static_cast<gpio_num_t>(PIN_BTN_BOOT));
    pinMode(PIN_BTN_BOOT, INPUT_PULLUP);

    rc = epaper.setPanelSize(DISPLAY_WIDTH, DISPLAY_HEIGHT);
    if (rc != BBEP_SUCCESS) {
        Serial.printf("[DISPLAY] FastEPD setPanelSize failed (rc=%d)\n", rc);
        return false;
    }

    epaper.ioPinMode(PIN_PCA_BTN_S3, INPUT);
    clearExpanderInterrupt();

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

void DisplayManager::powerSleepLight() {
    if (!_initialized) return;
    epaper.einkPower(0);
}

void DisplayManager::clearExpanderInterrupt() {
    if (!_initialized) return;
    (void)epaper.ioRead(0);
    (void)epaper.ioRead(PIN_PCA_BTN_S3);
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
            epaper.setFont(Roboto_Black_20);
            drawY = y - 10;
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

void DisplayManager::drawCenteredBoldSub(const String &text, int32_t y, int32_t minX, int32_t maxX, uint8_t color) {
    if (text.length() == 0 || !_initialized) return;

    String renderText = text;
    int32_t drawY = y;
    const int32_t maxWidth = maxX - minX;

    epaper.setFont(Roboto_Black_20);
    BB_RECT rect = {0, 0, 0, 0};
    epaper.getStringBox(renderText.c_str(), &rect);
    if (rect.w > maxWidth) {
        epaper.setFont(FONT_12x16);
        drawY = y - 16;
        epaper.getStringBox(renderText.c_str(), &rect);
    }
    while (rect.w > maxWidth && renderText.length() > 4) {
        renderText = renderText.substring(0, renderText.length() - 4) + "...";
        epaper.getStringBox(renderText.c_str(), &rect);
    }

    int32_t startX = minX + (maxWidth - rect.w) / 2;
    if (startX < minX) startX = minX;
    epaper.setTextColor(color, BBEP_TRANSPARENT);
    epaper.drawString(renderText.c_str(), startX, drawY);
}

void DisplayManager::drawCounterWidget(int32_t count) {
    epaper.fillRect(UI_COUNTER_X, UI_COUNTER_Y, UI_COUNTER_W, UI_COUNTER_H, BBEP_WHITE);
    epaper.drawRect(UI_COUNTER_X, UI_COUNTER_Y, UI_COUNTER_W, UI_COUNTER_H, BBEP_BLACK);
    epaper.drawLine(UI_COUNTER_X + UI_COUNTER_DEC_W, UI_COUNTER_Y,
                    UI_COUNTER_X + UI_COUNTER_DEC_W, UI_COUNTER_Y + UI_COUNTER_H - 1, BBEP_BLACK);

    drawCenteredBoldSub("-", UI_COUNTER_Y + 42, UI_COUNTER_X + 2, UI_COUNTER_X + UI_COUNTER_DEC_W - 2, BBEP_BLACK);
    char cntBuf[20];
    snprintf(cntBuf, sizeof(cntBuf), "%ld +", static_cast<long>(count));
    drawCenteredBoldSub(cntBuf, UI_COUNTER_Y + 42,
                        UI_COUNTER_X + UI_COUNTER_DEC_W + 4, UI_COUNTER_X + UI_COUNTER_W - 4, BBEP_BLACK);
}

void DisplayManager::drawNavigationBar() {
    epaper.drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, BBEP_BLACK);
    epaper.fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, BBEP_WHITE);

    epaper.drawRect(UI_NAV4_PREV_X, UI_NAV_BTN_Y, UI_NAV4_PREV_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("< Prev", UI_NAV_TEXT_Y, UI_NAV4_PREV_X, UI_NAV4_PREV_X + UI_NAV4_PREV_W, false, BBEP_BLACK);

    epaper.drawRect(UI_NAV4_LIB_X, UI_NAV_BTN_Y, UI_NAV4_LIB_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("Library", UI_NAV_TEXT_Y, UI_NAV4_LIB_X, UI_NAV4_LIB_X + UI_NAV4_LIB_W, false, BBEP_BLACK);

    epaper.drawRect(UI_NAV4_SYNC_X, UI_NAV_BTN_Y, UI_NAV4_SYNC_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("Sync (2x S3)", UI_NAV_TEXT_Y, UI_NAV4_SYNC_X, UI_NAV4_SYNC_X + UI_NAV4_SYNC_W, false, BBEP_BLACK);

    epaper.drawRect(UI_NAV4_NEXT_X, UI_NAV_BTN_Y, UI_NAV4_NEXT_W, UI_NAV_BTN_H, BBEP_BLACK);
    drawCenteredText("Next > (S3)", UI_NAV_TEXT_Y, UI_NAV4_NEXT_X, UI_NAV4_NEXT_X + UI_NAV4_NEXT_W, false, BBEP_BLACK);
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
    if (status.total == 0) { showEmptyQueue(status); return; }

    epaper.fillScreen(BBEP_WHITE);
    drawStatusBar(status);

    String titleText = item.title.length() > 0 ? item.title : "Barcode";
    drawCenteredText(titleText, UI_TITLE_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, true, BBEP_BLACK);

    BarcodeFormat fmt = item.getFormat();
    if (fmt == BARCODE_AUTO) fmt = BarcodeEngine::detectFormat(item.code);

    if (fmt == BARCODE_QR) {
        BarcodeEngine::renderQRCode(
            item.code, (DISPLAY_WIDTH - UI_QR_SIZE) / 2, UI_QR_Y, UI_QR_SIZE, UI_QR_SIZE,
            displayRectCallback, &epaper
        );
    } else {
        BarcodeEngine::renderCode128(
            item.code, UI_1D_X, UI_1D_Y, UI_1D_W, UI_1D_H, displayRectCallback, &epaper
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
    } else if (displayCode.length() > 54) {
        displayCode = displayCode.substring(0, 51) + "...";
    }
    drawCenteredBoldSub(displayCode, UI_CODE_TEXT_Y, UI_TITLE_MIN_X, UI_CODE_MAX_X, BBEP_BLACK);

    if (item.notes.length() > 0) {
        String sub = item.notes;
        if (sub.length() > 56) sub = sub.substring(0, 53) + "...";
        drawCenteredBoldSub(sub, UI_NOTES_TEXT_Y, UI_TITLE_MIN_X, UI_CODE_MAX_X, BBEP_BLACK);
    }

    drawCounterWidget(item.count);
    drawNavigationBar();
    updateScreen();
}

void DisplayManager::showMessage(const String &title, const String &message) {
    if (!_initialized) return;
    epaper.fillScreen(BBEP_WHITE);
    drawCenteredText(title, 220, UI_TITLE_MIN_X, UI_TITLE_MAX_X, true, BBEP_BLACK);
    drawCenteredBoldSub(message, 275, UI_TITLE_MIN_X, UI_TITLE_MAX_X, BBEP_BLACK);
    updateScreen();
}

void DisplayManager::showSleepBadge(const StatusBarContext &status) {
    if (!_initialized) return;
    StatusBarContext sleepingStatus = status;
    sleepingStatus.sleeping = true;
    drawStatusBar(sleepingStatus);

    epaper.drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, BBEP_BLACK);
    epaper.fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, BBEP_BLACK);
    drawCenteredText("SLEEPING - Press Wake Button", UI_NAV_TEXT_Y, 20, DISPLAY_WIDTH - 20, false, BBEP_WHITE);
    updateScreen();
}

void DisplayManager::updateScreen() {
    if (!_initialized) return;
    epaper.fullUpdate(CLEAR_FAST, false);
}
