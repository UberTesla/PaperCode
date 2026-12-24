#include "display_manager.h"
#include "display_internal.h"
#include "../config/ui_config.h"
#include "../core/barcode_engine.h"

void DisplayManager::showEmptyQueue(const StatusBarContext &status) {
    if (!_initialized) return;
    DisplayHal *hal = displayGetHal();

    hal->fillScreen(HAL_COLOR_WHITE);
    drawStatusBar(status);
    drawCenteredText("Queue Empty", UI_TITLE_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, true, HAL_COLOR_BLACK);

    if (status.mgmtQrPayload.length() > 0) {
        BarcodeEngine::renderQRCode(
            status.mgmtQrPayload,
            (DISPLAY_WIDTH - UI_QR_SIZE) / 2, UI_QR_Y, UI_QR_SIZE, UI_QR_SIZE,
            displayRectCallback, hal
        );
        drawCenteredText(status.mgmtLine1, UI_CODE_TEXT_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, HAL_COLOR_BLACK);
        drawCenteredText(status.mgmtLine2, UI_NOTES_TEXT_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, HAL_COLOR_BLACK);
    } else {
        drawCenteredText(status.mgmtLine1, UI_QR_Y + 100, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, HAL_COLOR_BLACK);
        drawCenteredText(status.mgmtLine2, UI_QR_Y + 140, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, HAL_COLOR_BLACK);
    }

    drawNavigationBar(false);
    updateScreen(false);
}
