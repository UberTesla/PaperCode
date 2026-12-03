#include "power_manager.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"
#include <Wire.h>
#include <esp_sleep.h>
#include <driver/gpio.h>

PowerManager Power;

PowerManager::PowerManager() : _frontlight(DEFAULT_FRONTLIGHT) {}

bool PowerManager::begin() {
    gpio_hold_dis(static_cast<gpio_num_t>(PIN_TOUCH_RST));
    gpio_deep_sleep_hold_dis();

    // Ensure frontlight boost driver (PT4103B23F) starts cleanly OFF
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcAttach(PIN_BL_EN, BL_PWM_FREQ_HZ, BL_PWM_RES_BITS);
#else
    ledcSetup(BL_PWM_CHANNEL, BL_PWM_FREQ_HZ, BL_PWM_RES_BITS);
    ledcAttachPin(PIN_BL_EN, BL_PWM_CHANNEL);
#endif
    setFrontlight(DEFAULT_FRONTLIGHT);

    Serial.println("[POWER] Frontlight initialized OFF (GPIO 11).");
    return true;
}

void PowerManager::setFrontlight(uint8_t brightness) {
    _frontlight = brightness;
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(PIN_BL_EN, brightness);
#else
    ledcWrite(BL_PWM_CHANNEL, brightness);
#endif
}

bool PowerManager::readBQ27220Word(uint8_t reg, uint16_t &value) {
    Wire.beginTransmission(ADDR_BQ27220);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    const uint8_t received = Wire.requestFrom(static_cast<uint8_t>(ADDR_BQ27220), static_cast<uint8_t>(2));
    if (received < 2) {
        return false;
    }

    uint8_t lsb = Wire.read();
    uint8_t msb = Wire.read();
    value = static_cast<uint16_t>(lsb | (msb << 8));
    return true;
}

bool PowerManager::readBattery(float &voltageV, int &percent) {
    uint16_t mv = 0;
    uint16_t soc = 0;
    bool okV = readBQ27220Word(BQ27220_REG_VOLT_MV, mv);
    bool okSoc = readBQ27220Word(BQ27220_REG_SOC_PCT, soc);

    if (!okV || mv < BATT_MIN_VALID_MV || mv > BATT_MAX_VALID_MV) {
        voltageV = 0.0f;
        percent = 0;
        return false;
    }

    voltageV = static_cast<float>(mv) / 1000.0f;
    if (okSoc && soc <= 100) {
        percent = static_cast<int>(soc);
    } else {
        int est = static_cast<int>((voltageV - 3.3f) / (4.2f - 3.3f) * 100.0f);
        percent = constrain(est, 0, 100);
    }
    return true;
}

float PowerManager::readBatteryVoltage() {
    float v = 0.0f;
    int pct = 0;
    readBattery(v, pct);
    return v;
}

int PowerManager::readBatteryPercent() {
    float v = 0.0f;
    int pct = 0;
    readBattery(v, pct);
    return pct;
}

bool PowerManager::wasWokenByButton() const {
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    return (cause == ESP_SLEEP_WAKEUP_EXT0 || cause == ESP_SLEEP_WAKEUP_EXT1);
}

void PowerManager::enterDeepSleep() {
    Serial.println("[POWER] Entering deep sleep (wake on BOOT GPIO 0)...");
    setFrontlight(0);
    Serial.flush();

    gpio_reset_pin(static_cast<gpio_num_t>(PIN_BTN_BOOT));
    pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
    esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(PIN_BTN_BOOT), 0);
    esp_deep_sleep_start();
}
