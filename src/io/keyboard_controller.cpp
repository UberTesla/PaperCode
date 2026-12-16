#include "keyboard_controller.h"
#include "../config/ui_config.h"

KeyboardController Keyboard;

namespace {

const char *KB_ROWS[4][3] = {
    {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"},
    {"qwertyuiop", "asdfghjkl", "zxcvbnm"},
    {"1234567890", "-/:._@#?=", "&+()*!%"},
    {"1234567890", "$^;,~'\"`\\", "[]{}|<>"}
};

}  // namespace

KeyboardController::KeyboardController() : _maxLen(80), _page(KB_UPPER) {}

void KeyboardController::open(const String &label, const String &initialValue, size_t maxLen) {
    _label = label;
    _text = initialValue;
    _maxLen = maxLen;
    _page = KB_UPPER;
}

KeyboardViewState KeyboardController::buildViewState() const {
    return {_label, _text, _page};
}

void KeyboardController::appendChar(char c) {
    if (_text.length() < _maxLen) {
        _text += c;
    }
}

KeyboardResult KeyboardController::handleTap(int16_t px, int16_t py) {
    const int32_t rowStep = UI_KB_ROW_H + UI_KB_ROW_GAP;

    if (py >= UI_KB_FOOT_Y) {
        return (px < DISPLAY_WIDTH / 2) ? KB_CANCEL : KB_SAVE;
    }

    // Row 0..2: Character keys
    for (int r = 0; r < 3; r++) {
        const int32_t ry = UI_KB_GRID_Y + r * rowStep;
        if (py >= ry && py <= ry + UI_KB_ROW_H) {
            const char *chars = KB_ROWS[_page][r];
            const int len = static_cast<int>(strlen(chars));
            if (r == 2) {
                const int slots = len + 2;  // 7 chars + 2-slot Backspace
                const int slot = constrain((px * slots) / DISPLAY_WIDTH, 0, slots - 1);
                if (slot < len) appendChar(chars[slot]);
                else if (_text.length() > 0) _text.remove(_text.length() - 1);
            } else {
                const int idx = constrain((px * len) / DISPLAY_WIDTH, 0, len - 1);
                appendChar(chars[idx]);
            }
            return KB_STAY;
        }
    }

    // Row 3: Mode / Shift / Space / Clear
    const int32_t r3y = UI_KB_GRID_Y + 3 * rowStep;
    if (py >= r3y && py <= r3y + UI_KB_ROW_H) {
        if (px < 175) {
            if (_page == KB_NUM) _page = KB_SYM2;
            else if (_page == KB_SYM2) _page = KB_UPPER;
            else _page = KB_NUM;
        } else if (px < 345) {
            _page = (_page == KB_UPPER) ? KB_LOWER : KB_UPPER;
        } else if (px < 700) {
            appendChar(' ');
        } else {
            _text = "";
        }
    }
    return KB_STAY;
}
