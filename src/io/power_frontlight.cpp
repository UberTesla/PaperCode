#include "power_manager.h"
#include "../config/app_config.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"

namespace {

uint8_t snapPct5(int pct, int minVal) {
    const int clamped = constrain(pct, minVal, 100);
    const int snapped = ((clamped + FRONTLIGHT_STEP_PCT / 2) / FRONTLIGHT_STEP_PCT) * FRONTLIGHT_STEP_PCT;
    return static_cast<uint8_t>(constrain(snapped, minVal, 100));
}

}  // namespace

uint8_t PowerManager::percentToPwm(uint8_t pct) {
    const int clamped = constrain(static_cast<int>(pct), 0, 100);
    return static_cast<uint8_t>((clamped * 255 + 50) / 100);
}

uint8_t PowerManager::pwmToPercent(uint8_t pwm) {
    const int rawPct = (static_cast<int>(pwm) * 100 + 127) / 255;
    return snapPct5(rawPct, 0);
}

void PowerManager::attachBacklightPwm() {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcAttach(PIN_BL_EN, BL_PWM_FREQ_HZ, BL_PWM_RES_BITS);
#else
    ledcSetup(BL_PWM_CHANNEL, BL_PWM_FREQ_HZ, BL_PWM_RES_BITS);
    ledcAttachPin(PIN_BL_EN, BL_PWM_CHANNEL);
#endif
}

void PowerManager::driveBacklightHardOff() {
    _outputPwm = 0;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(PIN_BL_EN, 0);
    ledcDetach(PIN_BL_EN);
#else
    ledcWrite(BL_PWM_CHANNEL, 0);
    ledcDetachPin(PIN_BL_EN);
#endif
    pinMode(PIN_BL_EN, OUTPUT);
    digitalWrite(PIN_BL_EN, LOW);
}

void PowerManager::writeBacklightPwm(uint8_t pwm) {
    _outputPwm = pwm;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(PIN_BL_EN, pwm);
#else
    ledcWrite(BL_PWM_CHANNEL, pwm);
#endif
}

void PowerManager::applyFrontlightRaw(uint8_t pwm, uint8_t pct) {
    _frontlight = pwm;
    _frontlightPct = pct;
    _autoDimState = AUTODIM_ACTIVE;
    if (pwm > 0) {
        _lastOnPwm = pwm;
        _restoreOnNextPress = false;
    }
    writeBacklightPwm(pwm);
}

void PowerManager::syncActiveSlotForPct(uint8_t pct) {
    if (pct == 0) {
        _activeSlot = 0;
        return;
    }
    if (_activeSlot >= 1 && _activeSlot <= LIGHT_PRESET_COUNT && _lightPresets[_activeSlot - 1] == pct) {
        _lastOnSlot = _activeSlot;
        return;
    }
    for (uint8_t i = 0; i < LIGHT_PRESET_COUNT; i++) {
        if (_lightPresets[i] == pct) {
            _activeSlot = i + 1;
            _lastOnSlot = _activeSlot;
            return;
        }
    }
    uint8_t bestSlot = 1;
    int bestDiff = abs(static_cast<int>(_lightPresets[0]) - static_cast<int>(pct));
    for (uint8_t i = 1; i < LIGHT_PRESET_COUNT; i++) {
        int diff = abs(static_cast<int>(_lightPresets[i]) - static_cast<int>(pct));
        if (diff < bestDiff) {
            bestDiff = diff;
            bestSlot = i + 1;
        }
    }
    _activeSlot = bestSlot;
    _lastOnSlot = _activeSlot;
}

void PowerManager::setFrontlight(uint8_t brightness) {
    const uint8_t pct = pwmToPercent(brightness);
    if (brightness == 0 && _frontlight > 0) {
        _lastOnPwm = _frontlight;
        if (_activeSlot > 0) _lastOnSlot = _activeSlot;
        _restoreOnNextPress = true;
    }
    applyFrontlightRaw(brightness, pct);
    syncActiveSlotForPct(pct);
}

void PowerManager::setFrontlightPercent(uint8_t pct) {
    const uint8_t snapped = snapPct5(pct, 0);
    if (snapped == 0 && _frontlight > 0) {
        _lastOnPwm = _frontlight;
        if (_activeSlot > 0) _lastOnSlot = _activeSlot;
        _restoreOnNextPress = true;
    }
    applyFrontlightRaw(percentToPwm(snapped), snapped);
    syncActiveSlotForPct(snapped);
}

uint8_t PowerManager::stepFrontlightPercent(int deltaPct) {
    const int nextPct = constrain(static_cast<int>(_frontlightPct) + deltaPct, 0, 100);
    setFrontlightPercent(static_cast<uint8_t>(nextPct));
    return _frontlightPct;
}

void PowerManager::setLightPresets(const uint8_t presets[LIGHT_PRESET_COUNT]) {
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) {
        _lightPresets[i] = snapPct5(presets[i], FRONTLIGHT_STEP_PCT);
    }
}

uint8_t PowerManager::getLightPreset(size_t idx) const {
    return (idx < LIGHT_PRESET_COUNT) ? _lightPresets[idx] : 0;
}

void PowerManager::setLightPreset(size_t idx, uint8_t pct) {
    if (idx >= LIGHT_PRESET_COUNT) return;
    _lightPresets[idx] = snapPct5(pct, FRONTLIGHT_STEP_PCT);
    if (_activeSlot == idx + 1) {
        applyFrontlightRaw(percentToPwm(_lightPresets[idx]), _lightPresets[idx]);
    }
}

void PowerManager::resetLightPresets() {
    _lightPresets[0] = DEFAULT_LIGHT_PRESET_1;
    _lightPresets[1] = DEFAULT_LIGHT_PRESET_2;
    _lightPresets[2] = DEFAULT_LIGHT_PRESET_3;
    if (_activeSlot >= 1 && _activeSlot <= LIGHT_PRESET_COUNT) {
        const uint8_t pct = _lightPresets[_activeSlot - 1];
        applyFrontlightRaw(percentToPwm(pct), pct);
    }
}

uint8_t PowerManager::selectLightSlot(uint8_t slot) {
    if (slot == 0 || slot > LIGHT_PRESET_COUNT) {
        if (_frontlight > 0) {
            _lastOnPwm = _frontlight;
            if (_activeSlot > 0) _lastOnSlot = _activeSlot;
            _restoreOnNextPress = true;
        }
        _activeSlot = 0;
        applyFrontlightRaw(0, 0);
        return 0;
    }
    _activeSlot = slot;
    _lastOnSlot = slot;
    _restoreOnNextPress = false;
    const uint8_t pct = _lightPresets[slot - 1];
    applyFrontlightRaw(percentToPwm(pct), pct);
    return _activeSlot;
}

uint8_t PowerManager::restoreLastFrontlight() {
    if (_autoDimState != AUTODIM_ACTIVE) {
        wakeAutoDim();
        return _activeSlot;
    }
    if (_frontlight > 0) return _activeSlot;

    const uint8_t slot = (_lastOnSlot >= 1 && _lastOnSlot <= LIGHT_PRESET_COUNT) ? _lastOnSlot : 1;
    if (_lastOnPwm > 0 && _lastOnPwm != percentToPwm(_lightPresets[slot - 1])) {
        _activeSlot = slot;
        _lastOnSlot = slot;
        _restoreOnNextPress = false;
        applyFrontlightRaw(_lastOnPwm, pwmToPercent(_lastOnPwm));
        return _activeSlot;
    }
    return selectLightSlot(slot);
}

uint8_t PowerManager::cycleLightSlot() {
    if (_autoDimState != AUTODIM_ACTIVE) {
        wakeAutoDim();
        return _activeSlot;
    }
    if (_activeSlot == 0) {
        if (_restoreOnNextPress) return restoreLastFrontlight();
        return selectLightSlot(1);
    }
    const uint8_t nextSlot = (_activeSlot + 1) % (LIGHT_PRESET_COUNT + 1);
    if (nextSlot == 0) {
        _activeSlot = 0;
        applyFrontlightRaw(0, 0);
        _restoreOnNextPress = false;
        return 0;
    }
    return selectLightSlot(nextSlot);
}

void PowerManager::updateAutoDim(bool enabled, uint32_t idleMs) {
    if (!enabled || _frontlight == 0) {
        if (_autoDimState != AUTODIM_ACTIVE) wakeAutoDim();
        return;
    }
    if (idleMs >= AUTODIM_OFF_TIMEOUT_MS) {
        if (_autoDimState != AUTODIM_OFF) {
            _autoDimState = AUTODIM_OFF;
            writeBacklightPwm(0);
        }
    } else if (idleMs >= AUTODIM_DIM_TIMEOUT_MS) {
        if (_autoDimState != AUTODIM_DIMMED) {
            _autoDimState = AUTODIM_DIMMED;
            writeBacklightPwm(min<uint8_t>(_frontlight, percentToPwm(AUTODIM_DIM_PCT)));
        }
    } else if (_autoDimState != AUTODIM_ACTIVE) {
        wakeAutoDim();
    }
}

bool PowerManager::wakeAutoDim() {
    if (_autoDimState == AUTODIM_ACTIVE) return false;
    _autoDimState = AUTODIM_ACTIVE;
    writeBacklightPwm(_frontlight);
    return true;
}
