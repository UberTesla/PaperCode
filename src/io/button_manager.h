#pragma once

#include <Arduino.h>

enum ButtonEvent {
    BTN_NONE = 0,
    BTN_SINGLE_CLICK,
    BTN_DOUBLE_CLICK,
    BTN_LONG_PRESS
};

class ButtonManager {
public:
    ButtonManager();
    ButtonEvent poll(bool rawPressed);

private:
    bool _pressed;
    bool _longFired;
    bool _pendingSingle;
    uint32_t _pressStartMs;
    uint32_t _lastEdgeMs;
    uint32_t _lastReleaseMs;
};

extern ButtonManager S3Button;
