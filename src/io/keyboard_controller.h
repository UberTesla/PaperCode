#pragma once

#include <Arduino.h>

enum KeyboardPage {
    KB_UPPER = 0,
    KB_LOWER,
    KB_NUM,
    KB_SYM2
};

enum KeyboardResult {
    KB_STAY = 0,
    KB_SAVE,
    KB_CANCEL
};

struct KeyboardViewState {
    String label;
    String text;
    KeyboardPage page;
};

class KeyboardController {
public:
    KeyboardController();
    void open(const String &label, const String &initialValue, size_t maxLen = 80);
    KeyboardResult handleTap(int16_t px, int16_t py);
    KeyboardViewState buildViewState() const;
    const String &getText() const { return _text; }

private:
    String _label;
    String _text;
    size_t _maxLen;
    KeyboardPage _page;
    void appendChar(char c);
};

extern KeyboardController Keyboard;
