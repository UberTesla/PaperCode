#include "power_manager.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"
#include <Wire.h>
#include <esp_sleep.h>
#include <driver/gpio.h>

PowerManager Power;

PowerManager::PowerManager() : _frontlight(DEFAULT_FRONTLIGHT), _frontlightPct(0) {}

uint8_t PowerManager::percentToPwm(uint8_t pct) {
    const int clamped = constrain(static_cast<int>(pct), 0, 100);
    return static_cast<uint8_t>((clamped * 255 + 50) / 100);
}

uint8_t PowerManager::pwmToPercent(uint8_t pwm) {
    const int rawPct = (static_cast<int>(pwm) * 100 + 127) / 255;
    const int snapped = ((rawPct + FRONTLIGHT_STEP_PCT / 2) / FRONTLIGHT_STEP_PCT) * FRONTLIGHT_STEP_PCT;
    return static_cast<uint8_t>(constrain(snapped, 0, 100));
}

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
    _frontlightPct = pwmToPercent(brightness);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(PIN_BL_EN, brightness);
#else
    ledcWrite(BL_PWM_CHANNEL, brightness);
#endif
}

void PowerManager::setFrontlightPercent(uint8_t pct) {
    const int snapped = ((constrain(static_cast<int>(pct), 0, 100) + FRONTLIGHT_STEP_PCT / 2) / FRONTLIGHT_STEP_PCT) * FRONTLIGHT_STEP_PCT;
    _frontlightPct = static_cast<uint8_t>(constrain(snapped, 0, 100));
    _frontlight = percentToPwm(_frontlightPct);
#if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
    ledcWrite(PIN_BL_EN, _frontlight);
#else
    ledcWrite(BL_PWM_CHANNEL, _frontlight);
#endif
}

uint8_t PowerManager::stepFrontlightPercent(int deltaPct) {
    const int nextPct = constrain(static_cast<int>(_frontlightPct) + deltaPct, 0, 100);
    setFrontlightPercent(static_cast<uint8_t>(nextPct));
    return _frontlightPct;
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

bool PowerManager::readBQ25896Reg(uint8_t reg, uint8_t &value) {
    Wire.beginTransmission(ADDR_BQ25896);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }
    const uint8_t received = Wire.requestFrom(static_cast<uint8_t>(ADDR_BQ25896), static_cast<uint8_t>(1));
    if (received < 1) {
        return false;
    }
    value = Wire.read();
    return true;
}

PowerStatus PowerManager::readPowerStatus() {
    PowerStatus st = {false, 0.0f, 0, CHARGE_NONE, 0};

    uint16_t mv = 0;
    uint16_t soc = 0;
    bool okV = readBQ27220Word(BQ27220_REG_VOLT_MV, mv);
    bool okSoc = readBQ27220Word(BQ27220_REG_SOC_PCT, soc);

    if (okV && mv >= BATT_MIN_VALID_MV && mv <= BATT_MAX_VALID_MV) {
        st.hasBattery = true;
        st.voltageV = static_cast<float>(mv) / 1000.0f;
        if (okSoc && soc <= 100) {
            st.percent = static_cast<int>(soc);
        } else {
            int est = static_cast<int>((st.voltageV - 3.3f) / (4.2f - 3.3f) * 100.0f);
            st.percent = constrain(est, 0, 100);
        }
    }

    uint16_t rawCurrent = 0;
    if (readBQ27220Word(BQ27220_REG_CURRENT_MA, rawCurrent)) {
        st.currentMa = static_cast<int16_t>(rawCurrent);
    }

    uint8_t sysStatus = 0;
    if (readBQ25896Reg(BQ25896_REG_SYS_STATUS, sysStatus)) {
        const uint8_t chrgStat = (sysStatus & BQ25896_CHRG_STAT_MASK) >> BQ25896_CHRG_STAT_SHIFT;
        const bool pg = (sysStatus & BQ25896_PG_STAT_MASK) != 0;

        if (chrgStat == BQ25896_CHRG_PRE || chrgStat == BQ25896_CHRG_FAST) {
            st.chargeState = CHARGE_CHARGING;
        } else if (chrgStat == BQ25896_CHRG_DONE) {
            st.chargeState = CHARGE_FULL;
        } else if (!st.hasBattery && pg) {
            st.chargeState = CHARGE_USB_ONLY;
        } else if (st.hasBattery && pg && st.currentMa > BATT_CHARGING_MA_THRESH) {
            st.chargeState = CHARGE_CHARGING;
        }
        return st;
    }

    // Fallback to BQ27220 flags if BQ25896 did not respond
    if (!st.hasBattery) {
        st.chargeState = CHARGE_USB_ONLY;
        return st;
    }

    uint16_t battStatus = 0;
    const bool okStatus = readBQ27220Word(BQ27220_REG_STATUS, battStatus);
    if (st.currentMa > BATT_CHARGING_MA_THRESH) {
        st.chargeState = CHARGE_CHARGING;
    } else if (okStatus && (battStatus & BQ27220_STATUS_FC) && !(battStatus & BQ27220_STATUS_DSG)) {
        st.chargeState = CHARGE_FULL;
    }
    return st;
}

String PowerManager::formatBatteryText(const PowerStatus &st) const {
    if (!st.hasBattery) {
        return "USB Power";
    }
    char buf[36];
    const char *suffix = "";
    if (st.chargeState == CHARGE_CHARGING) suffix = " CHG";
    else if (st.chargeState == CHARGE_FULL) suffix = " FULL";
    snprintf(buf, sizeof(buf), "%.2fV (%d%%)%s", st.voltageV, st.percent, suffix);
    return String(buf);
}

bool PowerManager::readBattery(float &voltageV, int &percent) {
    PowerStatus st = readPowerStatus();
    voltageV = st.voltageV;
    percent = st.percent;
    return st.hasBattery;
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
