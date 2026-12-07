#pragma once

#include <Arduino.h>

enum TouchAction {
    TOUCH_NONE = 0,
    TOUCH_PREV,
    TOUCH_NEXT,
    TOUCH_MENU,
    TOUCH_LIBRARY,
    TOUCH_LIGHT,
    TOUCH_SLEEP,
    TOUCH_SLEEP_NOW,
    TOUCH_COUNT_DEC,
    TOUCH_COUNT_INC
};

class TouchManager {
public:
    TouchManager();
    bool begin();
    bool pollTap(int16_t &px, int16_t &py);
    TouchAction mapBarcodeTap(int16_t px, int16_t py) const;
    TouchAction mapPortalTap(int16_t px, int16_t py) const;
    TouchAction pollAction();
    bool isAvailable() const { return _available; }

private:
    bool _available;
    bool _touchActive;
    uint8_t _releaseStreak;
    uint32_t _nextPollTime;
};

extern TouchManager Touch;
