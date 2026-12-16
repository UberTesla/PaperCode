#include "display_manager.h"
#include "display_internal.h"
#include "keyboard_controller.h"
#include "../config/ui_config.h"

namespace {

const char *KB_DISP_ROWS[4][3] = {
    {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"},
    {"qwertyuiop", "asdfghjkl", "zxcvbnm"},
    {"1234567890", "-/:._@#?=", "&+()*!%"},
    {"1234567890", "$^;,~'\"`\\", "[]{}|<>"}
};

void drawKeyBox(FASTEPD *epd, int32_t x, int32_t y, int32_t w, int32_t h, const String &txt, bool inverted) {
    if (inverted) epd->fillRect(x, y, w, h, BBEP_BLACK);
    else {
        epd->fillRect(x, y, w, h, BBEP_WHITE);
        epd->drawRect(x, y, w, h, BBEP_BLACK);
    }
    epd->setFont(FONT_12x16);
    BB_RECT rect = {0, 0, 0, 0};
    epd->getStringBox(txt.c_str(), &rect);
    int32_t tx = x + (w - rect.w) / 2;
    if (tx < x + 4) tx = x + 4;
    epd->setTextColor(inverted ? BBEP_WHITE : BBEP_BLACK, BBEP_TRANSPARENT);
    epd->drawString(txt.c_str(), tx, y + (h - 16) / 2);
}

}  // namespace

void DisplayManager::showKeyboard(const KeyboardViewState &view) {
    if (!_initialized) return;
    FASTEPD *epd = displayGetEpd();
    epd->fillScreen(BBEP_WHITE);

    epd->fillRect(0, 0, DISPLAY_WIDTH, UI_KB_HEADER_H, BBEP_BLACK);
    drawCenteredText(view.label, 18, 20, DISPLAY_WIDTH - 20, false, BBEP_WHITE);

    epd->drawRect(20, UI_KB_INPUT_Y, DISPLAY_WIDTH - 40, UI_KB_INPUT_H, BBEP_BLACK);
    String shown = view.text + "_";
    if (shown.length() > 70) shown = "..." + shown.substring(shown.length() - 67);
    epd->setFont(FONT_12x16);
    epd->setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);
    epd->drawString(shown.c_str(), 32, UI_KB_INPUT_Y + 20);

    const int32_t rowStep = UI_KB_ROW_H + UI_KB_ROW_GAP;
    for (int r = 0; r < 3; r++) {
        const int32_t ry = UI_KB_GRID_Y + r * rowStep;
        const char *chars = KB_DISP_ROWS[view.page][r];
        const int len = static_cast<int>(strlen(chars));
        const int slots = (r == 2) ? (len + 2) : len;
        const int32_t cellW = (DISPLAY_WIDTH - 20) / slots;
        for (int i = 0; i < len; i++) {
            char s[2] = {chars[i], 0};
            drawKeyBox(epd, 12 + i * cellW, ry, cellW - 6, UI_KB_ROW_H, s, false);
        }
        if (r == 2) {
            const int32_t bx = 12 + len * cellW;
            drawKeyBox(epd, bx, ry, DISPLAY_WIDTH - 12 - bx, UI_KB_ROW_H, "Bksp", false);
        }
    }

    const int32_t r3y = UI_KB_GRID_Y + 3 * rowStep;
    const char *symBtnLbl = (view.page == KB_NUM) ? "#$^" : ((view.page == KB_SYM2) ? "ABC" : "123");
    drawKeyBox(epd, 12, r3y, 158, UI_KB_ROW_H, symBtnLbl, false);
    drawKeyBox(epd, 178, r3y, 162, UI_KB_ROW_H, (view.page == KB_UPPER) ? "abc" : "ABC", false);
    drawKeyBox(epd, 348, r3y, 344, UI_KB_ROW_H, "Space", false);
    drawKeyBox(epd, 700, r3y, 248, UI_KB_ROW_H, "Clear", false);

    drawKeyBox(epd, 20, UI_KB_FOOT_Y, 445, UI_KB_FOOT_H, "Cancel", false);
    drawKeyBox(epd, 495, UI_KB_FOOT_Y, 445, UI_KB_FOOT_H, "Save", true);

    updateScreen();
}
