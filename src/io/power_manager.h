#pragma once

#include <Arduino.h>

class PowerManager {
public:
    PowerManager();
    bool begin();

    void setFrontlight(uint8_t brightness);
    uint8_t getFrontlight() const { return _frontlight; }

    bool readBattery(float &voltageV, int &percent);
    float readBatteryVoltage();
    int readBatteryPercent();

    bool wasWokenByButton() const;
    void enterDeepSleep();

private:
    uint8_t _frontlight;
    bool readBQ27220Word(uint8_t reg, uint16_t &value);
};

extern PowerManager Power;
