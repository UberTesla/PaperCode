#pragma once

#include <Arduino.h>
#include "../config/ui_config.h"

enum ChargeState {
    CHARGE_NONE = 0,
    CHARGE_CHARGING,
    CHARGE_FULL,
    CHARGE_USB_ONLY
};

enum AutoDimState {
    AUTODIM_ACTIVE = 0,
    AUTODIM_DIMMED,
    AUTODIM_OFF
};

struct PowerStatus {
    bool hasBattery;
    float voltageV;
    int percent;
    ChargeState chargeState;
    int16_t currentMa;
};

class PowerManager {
public:
    PowerManager();
    bool begin();

    static uint8_t percentToPwm(uint8_t pct);
    static uint8_t pwmToPercent(uint8_t pwm);

    void setFrontlight(uint8_t brightness);
    void setFrontlightPercent(uint8_t pct);
    uint8_t getFrontlight() const { return _frontlight; }
    uint8_t getFrontlightPercent() const { return _frontlightPct; }
    uint8_t stepFrontlightPercent(int deltaPct);

    void setLightPresets(const uint8_t presets[LIGHT_PRESET_COUNT]);
    uint8_t getLightPreset(size_t idx) const;
    void setLightPreset(size_t idx, uint8_t pct);
    void resetLightPresets();
    uint8_t getActiveLightSlot() const { return _activeSlot; }
    uint8_t selectLightSlot(uint8_t slot);
    uint8_t cycleLightSlot();
    uint8_t restoreLastFrontlight();
    void updateAutoDim(bool enabled, uint32_t idleMs);
    bool wakeAutoDim();
    bool isAutoDimmed() const { return _autoDimState != AUTODIM_ACTIVE; }
    bool isBacklightHardwareOff() const { return _outputPwm == 0; }

    PowerStatus readPowerStatus();
    String formatBatteryText(const PowerStatus &st) const;

    bool readBattery(float &voltageV, int &percent);
    float readBatteryVoltage();
    int readBatteryPercent();

    bool wasWokenByButton() const;
    void enterDeepSleep();
    bool enterLightSleepForS3Wake();
    String describeLauncherTarget() const;
    void rebootToLauncher();

private:
    uint8_t _frontlight;
    uint8_t _frontlightPct;
    uint8_t _lightPresets[LIGHT_PRESET_COUNT];
    uint8_t _activeSlot;
    uint8_t _lastOnSlot;
    uint8_t _lastOnPwm;
    bool _restoreOnNextPress;
    AutoDimState _autoDimState;
    uint8_t _outputPwm;

    void attachBacklightPwm();
    void driveBacklightHardOff();
    void writeBacklightPwm(uint8_t pwm);
    void applyFrontlightRaw(uint8_t pwm, uint8_t pct);
    void syncActiveSlotForPct(uint8_t pct);
    bool readBQ27220Word(uint8_t reg, uint16_t &value);
    bool readBQ25896Reg(uint8_t reg, uint8_t &value);
};

extern PowerManager Power;
