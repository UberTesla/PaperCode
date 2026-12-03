#include "touch_manager.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"
#include <Wire.h>
#include <TouchDrvGT911.hpp>

TouchManager Touch;
static TouchDrvGT911 touchDrv;

TouchManager::TouchManager()
    : _available(false), _touchActive(false), _releaseStreak(0), _nextPollTime(0) {}

bool TouchManager::begin() {
    // FastEPD initializes Wire(39, 40) first; only set pins for GT911 reset & IRQ
    touchDrv.setPins(PIN_TOUCH_RST, PIN_TOUCH_INT);

    uint8_t touchAddress = 0;
    if (touchDrv.begin(Wire, ADDR_GT911_PRIMARY)) {
        touchAddress = ADDR_GT911_PRIMARY;
    } else if (touchDrv.begin(Wire, ADDR_GT911_ALT)) {
        touchAddress = ADDR_GT911_ALT;
    }

    if (touchAddress == 0) {
        Serial.println("[TOUCH] GT911 touch controller not detected.");
        _available = false;
        return false;
    }

    // GT911 reports native 540x960 portrait coordinates; transform to 960x540 landscape
    touchDrv.setMaxCoordinates(DISPLAY_WIDTH - 1, DISPLAY_HEIGHT - 1);
    touchDrv.setSwapXY(true);
    touchDrv.setMirrorXY(false, true);

    _available = true;
    _touchActive = false;
    _releaseStreak = 0;
    _nextPollTime = millis() + TOUCH_INIT_DELAY_MS;

    Serial.printf("[TOUCH] GT911 initialized at 0x%02X.\n", touchAddress);
    return true;
}

static const char *actionName(TouchAction action) {
    switch (action) {
        case TOUCH_PREV:    return "PREV";
        case TOUCH_NEXT:    return "NEXT";
        case TOUCH_MENU:    return "SYNC_MENU";
        case TOUCH_LIBRARY: return "LIBRARY";
        case TOUCH_LIGHT:   return "LIGHT_TOGGLE";
        case TOUCH_SLEEP:   return "SLEEP_TOGGLE";
        default:            return "NONE";
    }
}

bool TouchManager::pollTap(int16_t &px, int16_t &py) {
    if (!_available || millis() < _nextPollTime) {
        return false;
    }

    int16_t x[1] = {0};
    int16_t y[1] = {0};
    const uint8_t touched = touchDrv.getPoint(x, y, 1);
    _nextPollTime = millis() + TOUCH_POLL_MS;

    // Require confirmed finger release before registering another tap
    if (_touchActive) {
        if (touched > 0) {
            _releaseStreak = 0;
        } else if (++_releaseStreak >= TOUCH_RELEASE_SAMPLES) {
            _touchActive = false;
            _releaseStreak = 0;
        }
        return false;
    }

    if (touched == 0) {
        return false;
    }

    _touchActive = true;
    _releaseStreak = 0;
    px = x[0];
    py = y[0];
    Serial.printf("[TOUCH] Tap at X=%d, Y=%d\n", px, py);
    return true;
}

TouchAction TouchManager::mapBarcodeTap(int16_t px, int16_t py) const {
    TouchAction action = TOUCH_NONE;

    if (py >= TOUCH_ZONE_NAV_MIN_Y) {
        if (px < TOUCH_NAV4_PREV_MAX_X) {
            action = TOUCH_PREV;
        } else if (px <= TOUCH_NAV4_LIB_MAX_X) {
            action = TOUCH_LIBRARY;
        } else if (px <= TOUCH_NAV4_SYNC_MAX_X) {
            action = TOUCH_MENU;
        } else {
            action = TOUCH_NEXT;
        }
    } else if (py <= TOUCH_ZONE_TOP_MAX_Y) {
        if (px >= TOUCH_TOP_LIGHT_MIN_X && px <= TOUCH_TOP_LIGHT_MAX_X) {
            action = TOUCH_LIGHT;
        } else if (px >= TOUCH_TOP_SLEEP_MIN_X && px <= TOUCH_TOP_SLEEP_MAX_X) {
            action = TOUCH_SLEEP;
        } else if (px < TOUCH_TOP_LIGHT_MIN_X) {
            action = TOUCH_MENU;
        } else {
            action = TOUCH_NONE;
        }
    } else {
        action = (px < DISPLAY_WIDTH / 2) ? TOUCH_PREV : TOUCH_NEXT;
    }

    Serial.printf("[TOUCH] Mapped barcode action -> %s\n", actionName(action));
    return action;
}

TouchAction TouchManager::pollAction() {
    int16_t px = 0;
    int16_t py = 0;
    if (!pollTap(px, py)) {
        return TOUCH_NONE;
    }
    return mapBarcodeTap(px, py);
}
