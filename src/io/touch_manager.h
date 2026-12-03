#pragma once

#include <Arduino.h>

enum TouchAction {
    TOUCH_NONE = 0,
    TOUCH_PREV,
    TOUCH_NEXT,
    TOUCH_MENU,
    TOUCH_LIGHT,
    TOUCH_SLEEP
};

class TouchManager {
public:
    TouchManager();
    bool begin();
    TouchAction pollAction();
    bool isAvailable() const { return _available; }

private:
    bool _available;
    bool _touchActive;
    uint8_t _releaseStreak;
    uint32_t _nextPollTime;
};

extern TouchManager Touch;
