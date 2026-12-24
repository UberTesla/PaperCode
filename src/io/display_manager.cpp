#include "display_manager.h"
#include "display_internal.h"
#include "../config/ui_config.h"
#include "../core/barcode_engine.h"

DisplayManager Display;

DisplayHal *displayGetHal() {
    return displayGetPlatformHal();
}

void displayRectCallback(int32_t x, int32_t y, int32_t w, int32_t h, bool black, void *ctx) {
    DisplayHal *hal = static_cast<DisplayHal *>(ctx);
    hal->fillRect(x, y, w, h, black ? HAL_COLOR_BLACK : HAL_COLOR_WHITE);
}

DisplayManager::DisplayManager() : _initialized(false) {}

bool DisplayManager::begin() {
    DisplayHal *hal = displayGetHal();
    if (!hal || !hal->begin()) {
        return false;
    }
    _initialized = true;
    return true;
}

void DisplayManager::powerOff() {
    if (!_initialized) return;
    displayGetHal()->powerOff();
}

void DisplayManager::powerSleepLight() {
    if (!_initialized) return;
    displayGetHal()->powerSleepLight();
}

void DisplayManager::clearExpanderInterrupt() {
    if (!_initialized) return;
    displayGetHal()->clearExpanderInterrupt();
}

bool DisplayManager::readExpanderButtonS3() {
    if (!_initialized) return false;
    return displayGetHal()->readButtonS3();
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
    DisplayHal *hal = displayGetHal();

    String renderText = text;
    int32_t drawY = y;
    const int32_t maxWidth = maxX - minX;
    int32_t textW = 0;
    int32_t textH = 0;

    if (titleFont) {
        hal->setFont(HAL_FONT_ROBOTO_32);
        hal->measureText(renderText.c_str(), textW, textH);
        if (textW > maxWidth) {
            hal->setFont(HAL_FONT_ROBOTO_20);
            drawY = y - 10;
        }
    } else {
        hal->setFont(HAL_FONT_12x16);
    }

    hal->measureText(renderText.c_str(), textW, textH);
    while (textW > maxWidth && renderText.length() > 4) {
        renderText = renderText.substring(0, renderText.length() - 4) + "...";
        hal->measureText(renderText.c_str(), textW, textH);
    }

    int32_t startX = minX + (maxWidth - textW) / 2;
    if (startX < minX) startX = minX;

    hal->setTextColor(color, HAL_COLOR_TRANSPARENT);
    hal->drawString(renderText.c_str(), startX, drawY);
}

void DisplayManager::drawCenteredBoldSub(const String &text, int32_t y, int32_t minX, int32_t maxX, uint8_t color) {
    if (text.length() == 0 || !_initialized) return;
    DisplayHal *hal = displayGetHal();

    String renderText = text;
    int32_t drawY = y;
    const int32_t maxWidth = maxX - minX;
    int32_t textW = 0;
    int32_t textH = 0;

    hal->setFont(HAL_FONT_ROBOTO_20);
    hal->measureText(renderText.c_str(), textW, textH);
    if (textW > maxWidth) {
        hal->setFont(HAL_FONT_12x16);
        drawY = y - 16;
        hal->measureText(renderText.c_str(), textW, textH);
    }
    while (textW > maxWidth && renderText.length() > 4) {
        renderText = renderText.substring(0, renderText.length() - 4) + "...";
        hal->measureText(renderText.c_str(), textW, textH);
    }

    int32_t startX = minX + (maxWidth - textW) / 2;
    if (startX < minX) startX = minX;
    hal->setTextColor(color, HAL_COLOR_TRANSPARENT);
    hal->drawString(renderText.c_str(), startX, drawY);
}

void DisplayManager::drawCounterWidget(int32_t count) {
    DisplayHal *hal = displayGetHal();
    hal->fillRect(UI_COUNTER_X, UI_COUNTER_Y, UI_COUNTER_W, UI_COUNTER_H, HAL_COLOR_WHITE);
    hal->drawRect(UI_COUNTER_X, UI_COUNTER_Y, UI_COUNTER_W, UI_COUNTER_H, HAL_COLOR_BLACK);
    hal->drawLine(UI_COUNTER_X + UI_COUNTER_DEC_W, UI_COUNTER_Y,
                  UI_COUNTER_X + UI_COUNTER_DEC_W, UI_COUNTER_Y + UI_COUNTER_H - 1, HAL_COLOR_BLACK);

    drawCenteredBoldSub("-", UI_COUNTER_Y + 42, UI_COUNTER_X + 2, UI_COUNTER_X + UI_COUNTER_DEC_W - 2, HAL_COLOR_BLACK);
    char cntBuf[20];
    snprintf(cntBuf, sizeof(cntBuf), "%ld +", static_cast<long>(count));
    drawCenteredBoldSub(cntBuf, UI_COUNTER_Y + 42,
                        UI_COUNTER_X + UI_COUNTER_DEC_W + 4, UI_COUNTER_X + UI_COUNTER_W - 4, HAL_COLOR_BLACK);
}

void DisplayManager::drawNavigationBar(bool canPage) {
    DisplayHal *hal = displayGetHal();
    hal->drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, HAL_COLOR_BLACK);
    hal->fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, HAL_COLOR_WHITE);

    displayDrawButton(hal, UI_NAV4_PREV_X, UI_NAV_BTN_Y, UI_NAV4_PREV_W, UI_NAV_BTN_H, "< Prev", false, !canPage);
    displayDrawButton(hal, UI_NAV4_LIB_X, UI_NAV_BTN_Y, UI_NAV4_LIB_W, UI_NAV_BTN_H, "Library", false);
    displayDrawButton(hal, UI_NAV4_SYNC_X, UI_NAV_BTN_Y, UI_NAV4_SYNC_W, UI_NAV_BTN_H, "Sync (2x S3)", false);
    displayDrawButton(hal, UI_NAV4_NEXT_X, UI_NAV_BTN_Y, UI_NAV4_NEXT_W, UI_NAV_BTN_H, "Next > (S3)", false, !canPage);
}

void DisplayManager::drawSyncFooter(const String &centerLabel) {
    DisplayHal *hal = displayGetHal();
    hal->drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, HAL_COLOR_BLACK);
    hal->fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, HAL_COLOR_WHITE);

    hal->drawRect(UI_NAV_PREV_X, UI_NAV_BTN_Y, UI_NAV_PREV_W, UI_NAV_BTN_H, HAL_COLOR_BLACK);
    drawCenteredText("< Exit (S3)", UI_NAV_TEXT_Y, UI_NAV_PREV_X, UI_NAV_PREV_X + UI_NAV_PREV_W, false, HAL_COLOR_BLACK);

    hal->drawRect(UI_NAV_MENU_X, UI_NAV_BTN_Y, UI_NAV_MENU_W, UI_NAV_BTN_H, HAL_COLOR_BLACK);
    drawCenteredText(centerLabel, UI_NAV_TEXT_Y, UI_NAV_MENU_X, UI_NAV_MENU_X + UI_NAV_MENU_W, false, HAL_COLOR_BLACK);

    hal->drawRect(UI_NAV_NEXT_X, UI_NAV_BTN_Y, UI_NAV_NEXT_W, UI_NAV_BTN_H, HAL_COLOR_BLACK);
    drawCenteredText("Exit >", UI_NAV_TEXT_Y, UI_NAV_NEXT_X, UI_NAV_NEXT_X + UI_NAV_NEXT_W, false, HAL_COLOR_BLACK);
}

void DisplayManager::showBarcode(const BarcodeItem &item, const StatusBarContext &status) {
    if (!_initialized) return;
    if (status.total == 0) { showEmptyQueue(status); return; }
    DisplayHal *hal = displayGetHal();

    hal->fillScreen(HAL_COLOR_WHITE);
    drawStatusBar(status);

    String titleText = item.title.length() > 0 ? item.title : "Barcode";
    drawCenteredText(titleText, UI_TITLE_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, true, HAL_COLOR_BLACK);

    BarcodeFormat fmt = item.getFormat();
    if (fmt == BARCODE_AUTO) fmt = BarcodeEngine::detectFormat(item.code);

    if (fmt == BARCODE_QR) {
        BarcodeEngine::renderQRCode(
            item.code, (DISPLAY_WIDTH - UI_QR_SIZE) / 2, UI_QR_Y, UI_QR_SIZE, UI_QR_SIZE,
            displayRectCallback, hal
        );
    } else {
        BarcodeEngine::renderCode128(
            item.code, UI_1D_X, UI_1D_Y, UI_1D_W, UI_1D_H, displayRectCallback, hal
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
    drawCenteredBoldSub(displayCode, UI_CODE_TEXT_Y, UI_TITLE_MIN_X, UI_CODE_MAX_X, HAL_COLOR_BLACK);

    if (item.notes.length() > 0) {
        String sub = item.notes;
        if (sub.length() > 56) sub = sub.substring(0, 53) + "...";
        drawCenteredBoldSub(sub, UI_NOTES_TEXT_Y, UI_TITLE_MIN_X, UI_CODE_MAX_X, HAL_COLOR_BLACK);
    }

    drawCounterWidget(item.count);
    drawNavigationBar(status.total > 1);
    updateScreen(false);
}

void DisplayManager::showMessage(const String &title, const String &message) {
    if (!_initialized) return;
    DisplayHal *hal = displayGetHal();
    hal->fillScreen(HAL_COLOR_WHITE);
    drawCenteredText(title, 220, UI_TITLE_MIN_X, UI_TITLE_MAX_X, true, HAL_COLOR_BLACK);
    drawCenteredBoldSub(message, 275, UI_TITLE_MIN_X, UI_TITLE_MAX_X, HAL_COLOR_BLACK);
    updateScreen(false);
}

void DisplayManager::showSleepBadge(const StatusBarContext &status) {
    if (!_initialized) return;
    DisplayHal *hal = displayGetHal();
    StatusBarContext sleepingStatus = status;
    sleepingStatus.sleeping = true;
    drawStatusBar(sleepingStatus);

    hal->drawLine(0, UI_NAV_TOP_Y, DISPLAY_WIDTH - 1, UI_NAV_TOP_Y, HAL_COLOR_BLACK);
    hal->fillRect(0, UI_NAV_TOP_Y + 1, DISPLAY_WIDTH, DISPLAY_HEIGHT - UI_NAV_TOP_Y - 1, HAL_COLOR_BLACK);
    drawCenteredText("SLEEPING - Press Wake Button", UI_NAV_TEXT_Y, 20, DISPLAY_WIDTH - 20, false, HAL_COLOR_WHITE);
    updateScreen(false);
}

void DisplayManager::partialUpdate(int32_t x, int32_t y, int32_t w, int32_t h) {
    if (!_initialized) return;
    displayGetHal()->partialUpdate(x, y, w, h);
}

void DisplayManager::updateScreen(bool partial) {
    if (!_initialized) return;
    DisplayHal *hal = displayGetHal();
    if (partial) hal->partialUpdate(0, 0, DISPLAY_WIDTH, DISPLAY_HEIGHT);
    else hal->fullUpdate();
}
