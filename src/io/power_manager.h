#pragma once

#include <Arduino.h>

enum ChargeState {
    CHARGE_NONE = 0,
    CHARGE_CHARGING,
    CHARGE_FULL,
    CHARGE_USB_ONLY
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

    PowerStatus readPowerStatus();
    String formatBatteryText(const PowerStatus &st) const;

    bool readBattery(float &voltageV, int &percent);
    float readBatteryVoltage();
    int readBatteryPercent();

    bool wasWokenByButton() const;
    void enterDeepSleep();

private:
    uint8_t _frontlight;
    uint8_t _frontlightPct;
    bool readBQ27220Word(uint8_t reg, uint16_t &value);
    bool readBQ25896Reg(uint8_t reg, uint8_t &value);
};

extern PowerManager Power;
