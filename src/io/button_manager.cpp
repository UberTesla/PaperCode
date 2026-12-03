#include "button_manager.h"
#include "../config/app_config.h"

ButtonManager S3Button;

ButtonManager::ButtonManager()
    : _pressed(false),
      _longFired(false),
      _pendingSingle(false),
      _pressStartMs(0),
      _lastEdgeMs(0),
      _lastReleaseMs(0) {}

ButtonEvent ButtonManager::poll(bool rawPressed) {
    const uint32_t now = millis();
    ButtonEvent ev = BTN_NONE;

    if (rawPressed != _pressed && (now - _lastEdgeMs) >= BTN_DEBOUNCE_MS) {
        _pressed = rawPressed;
        _lastEdgeMs = now;

        if (_pressed) {
            _pressStartMs = now;
            _longFired = false;
        } else if (!_longFired) {
            if (_pendingSingle && (now - _lastReleaseMs) <= DOUBLE_CLICK_MS) {
                _pendingSingle = false;
                ev = BTN_DOUBLE_CLICK;
            } else {
                _pendingSingle = true;
                _lastReleaseMs = now;
            }
        }
    }

    if (_pressed && !_longFired && (now - _pressStartMs) >= LONG_PRESS_MS) {
        _longFired = true;
        _pendingSingle = false;
        ev = BTN_LONG_PRESS;
    }

    if (ev == BTN_NONE && _pendingSingle && !_pressed && (now - _lastReleaseMs) > DOUBLE_CLICK_MS) {
        _pendingSingle = false;
        ev = BTN_SINGLE_CLICK;
    }

    return ev;
}
