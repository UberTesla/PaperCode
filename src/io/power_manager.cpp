#include "power_manager.h"
#include "../config/app_config.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"
#include <Wire.h>
#include <bootloader_common.h>
#include <esp_image_format.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_sleep.h>
#include <esp_system.h>
#include <driver/gpio.h>
#include <driver/rtc_io.h>

PowerManager Power;

namespace {

bool containsIgnoreCase(const char *haystack, const char *needle) {
    if (!haystack || !needle) return false;
    String h(haystack);
    String n(needle);
    h.toLowerCase();
    n.toLowerCase();
    return h.indexOf(n) >= 0;
}

bool hasEspImageMagic(const esp_partition_t *part) {
    if (!part) return false;
    uint8_t magic = 0;
    return esp_partition_read(part, 0, &magic, 1) == ESP_OK && magic == ESP_IMAGE_HEADER_MAGIC;
}

void rebootViaDeepSleepTimer() {
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
#if defined(CONFIG_BOOTLOADER_SKIP_VALIDATE_IN_DEEP_SLEEP) || defined(CONFIG_BOOTLOADER_CUSTOM_RESERVE_RTC)
    bootloader_common_reset_rtc_retain_mem();
#endif
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_SLOW_MEM, ESP_PD_OPTION_OFF);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_FAST_MEM, ESP_PD_OPTION_OFF);
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_OFF);
    esp_sleep_enable_timer_wakeup(LAUNCHER_REBOOT_DEEP_SLEEP_US);
    Serial.flush();
    esp_deep_sleep_start();
}

bool findLauncherTarget(bool verboseLog, esp_partition_t &outTarget) {
    const esp_partition_t *running = esp_ota_get_running_partition();
    const esp_partition_t *byTest = nullptr;
    const esp_partition_t *byName = nullptr;
    const esp_partition_t *byFactory = nullptr;
    const esp_partition_t *byOta0 = nullptr;
    const esp_partition_t *byAnyOther = nullptr;

    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, nullptr);
    while (it != nullptr) {
        const esp_partition_t *part = esp_partition_get(it);
        if (part != nullptr && part != running) {
            esp_app_desc_t desc = {};
            const bool descValid = (esp_ota_get_partition_description(part, &desc) == ESP_OK);
            const bool valid = descValid || (part->subtype == ESP_PARTITION_SUBTYPE_APP_TEST && hasEspImageMagic(part));
            if (verboseLog) {
                Serial.printf("[POWER] App slot '%s' subtype=0x%02X addr=0x%06X proj='%s'\n",
                              part->label, static_cast<unsigned int>(part->subtype),
                              static_cast<unsigned int>(part->address),
                              descValid ? desc.project_name : (valid ? "<raw-app>" : "<empty>"));
            }
            if (valid) {
                if (!byTest && part->subtype == ESP_PARTITION_SUBTYPE_APP_TEST) byTest = part;
                if (!byName && (containsIgnoreCase(part->label, "launcher") ||
                                (descValid && containsIgnoreCase(desc.project_name, "launcher")))) byName = part;
                if (!byFactory && part->subtype == ESP_PARTITION_SUBTYPE_APP_FACTORY) byFactory = part;
                if (!byOta0 && part->subtype == ESP_PARTITION_SUBTYPE_APP_OTA_0) byOta0 = part;
                if (!byAnyOther) byAnyOther = part;
            }
        }
        it = esp_partition_next(it);
    }
    const esp_partition_t *winner = byTest ? byTest : (byName ? byName : (byFactory ? byFactory : (byOta0 ? byOta0 : byAnyOther)));
    const bool found = (winner != nullptr);
    if (found) outTarget = *winner;
    esp_partition_iterator_release(it);
    return found;
}

}  // namespace

PowerManager::PowerManager()
    : _frontlight(DEFAULT_FRONTLIGHT),
      _frontlightPct(0),
      _lightPresets{DEFAULT_LIGHT_PRESET_1, DEFAULT_LIGHT_PRESET_2, DEFAULT_LIGHT_PRESET_3},
      _activeSlot(0),
      _lastOnSlot(1),
      _lastOnPwm(percentToPwm(DEFAULT_LIGHT_PRESET_1)),
      _restoreOnNextPress(false),
      _autoDimState(AUTODIM_ACTIVE),
      _outputPwm(0) {}

bool PowerManager::begin() {
    rtc_gpio_hold_dis(static_cast<gpio_num_t>(PIN_BL_EN));
    rtc_gpio_deinit(static_cast<gpio_num_t>(PIN_BL_EN));
    rtc_gpio_deinit(static_cast<gpio_num_t>(PIN_BTN_BOOT));
    gpio_hold_dis(static_cast<gpio_num_t>(PIN_BL_EN));
    gpio_hold_dis(static_cast<gpio_num_t>(PIN_TOUCH_RST));
    gpio_deep_sleep_hold_dis();

    attachBacklightPwm();
    setFrontlight(DEFAULT_FRONTLIGHT);

    Serial.println("[POWER] Frontlight initialized OFF (GPIO 11).");
    return true;
}

bool PowerManager::readBQ27220Word(uint8_t reg, uint16_t &value) {
    Wire.beginTransmission(ADDR_BQ27220);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(static_cast<uint8_t>(ADDR_BQ27220), static_cast<uint8_t>(2)) < 2) return false;
    uint8_t lsb = Wire.read();
    uint8_t msb = Wire.read();
    value = static_cast<uint16_t>(lsb | (msb << 8));
    return true;
}

bool PowerManager::readBQ25896Reg(uint8_t reg, uint8_t &value) {
    Wire.beginTransmission(ADDR_BQ25896);
    Wire.write(reg);
    if (Wire.endTransmission(false) != 0) return false;
    if (Wire.requestFrom(static_cast<uint8_t>(ADDR_BQ25896), static_cast<uint8_t>(1)) < 1) return false;
    value = Wire.read();
    return true;
}

PowerStatus PowerManager::readPowerStatus() {
    PowerStatus st = {false, 0.0f, 0, CHARGE_NONE, 0};
    uint16_t mv = 0, soc = 0;
    bool okV = readBQ27220Word(BQ27220_REG_VOLT_MV, mv);
    bool okSoc = readBQ27220Word(BQ27220_REG_SOC_PCT, soc);

    if (okV && mv >= BATT_MIN_VALID_MV && mv <= BATT_MAX_VALID_MV) {
        st.hasBattery = true;
        st.voltageV = static_cast<float>(mv) / 1000.0f;
        st.percent = (okSoc && soc <= 100) ? static_cast<int>(soc)
                                           : constrain(static_cast<int>((st.voltageV - 3.3f) / 0.9f * 100.0f), 0, 100);
    }

    uint16_t rawCurrent = 0;
    if (readBQ27220Word(BQ27220_REG_CURRENT_MA, rawCurrent)) {
        st.currentMa = static_cast<int16_t>(rawCurrent);
    }

    uint8_t sysStatus = 0;
    if (readBQ25896Reg(BQ25896_REG_SYS_STATUS, sysStatus)) {
        const uint8_t chrgStat = (sysStatus & BQ25896_CHRG_STAT_MASK) >> BQ25896_CHRG_STAT_SHIFT;
        const bool pg = (sysStatus & BQ25896_PG_STAT_MASK) != 0;
        if (chrgStat == BQ25896_CHRG_PRE || chrgStat == BQ25896_CHRG_FAST) st.chargeState = CHARGE_CHARGING;
        else if (chrgStat == BQ25896_CHRG_DONE) st.chargeState = CHARGE_FULL;
        else if (!st.hasBattery && pg) st.chargeState = CHARGE_USB_ONLY;
        else if (st.hasBattery && pg && st.currentMa > BATT_CHARGING_MA_THRESH) st.chargeState = CHARGE_CHARGING;
        return st;
    }

    if (!st.hasBattery) { st.chargeState = CHARGE_USB_ONLY; return st; }
    uint16_t battStatus = 0;
    const bool okStatus = readBQ27220Word(BQ27220_REG_STATUS, battStatus);
    if (st.currentMa > BATT_CHARGING_MA_THRESH) st.chargeState = CHARGE_CHARGING;
    else if (okStatus && (battStatus & BQ27220_STATUS_FC) && !(battStatus & BQ27220_STATUS_DSG)) st.chargeState = CHARGE_FULL;
    return st;
}

String PowerManager::formatBatteryText(const PowerStatus &st) const {
    if (!st.hasBattery) return "USB Power";
    char buf[36];
    const char *suffix = (st.chargeState == CHARGE_CHARGING) ? " CHG" : ((st.chargeState == CHARGE_FULL) ? " FULL" : "");
    snprintf(buf, sizeof(buf), "%.2fV (%d%%)%s", st.voltageV, st.percent, suffix);
    return String(buf);
}

bool PowerManager::readBattery(float &voltageV, int &percent) {
    PowerStatus st = readPowerStatus();
    voltageV = st.voltageV;
    percent = st.percent;
    return st.hasBattery;
}

float PowerManager::readBatteryVoltage() { float v = 0; int p = 0; readBattery(v, p); return v; }
int PowerManager::readBatteryPercent() { float v = 0; int p = 0; readBattery(v, p); return p; }

bool PowerManager::wasWokenByButton() const {
    esp_sleep_wakeup_cause_t cause = esp_sleep_get_wakeup_cause();
    return (cause == ESP_SLEEP_WAKEUP_EXT0 || cause == ESP_SLEEP_WAKEUP_EXT1);
}

void PowerManager::enterDeepSleep() {
    Serial.println("[POWER] Entering deep sleep (wake on BOOT GPIO 0)...");
    applyFrontlightRaw(0, 0);
    driveBacklightHardOff();

    rtc_gpio_init(static_cast<gpio_num_t>(PIN_BL_EN));
    rtc_gpio_set_direction(static_cast<gpio_num_t>(PIN_BL_EN), RTC_GPIO_MODE_OUTPUT_ONLY);
    rtc_gpio_set_level(static_cast<gpio_num_t>(PIN_BL_EN), 0);
    rtc_gpio_hold_en(static_cast<gpio_num_t>(PIN_BL_EN));
    gpio_deep_sleep_hold_en();

    pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
    const uint32_t waitStart = millis();
    while (digitalRead(PIN_BTN_BOOT) == LOW && (millis() - waitStart) < 1500) delay(10);

    rtc_gpio_init(static_cast<gpio_num_t>(PIN_BTN_BOOT));
    rtc_gpio_set_direction(static_cast<gpio_num_t>(PIN_BTN_BOOT), RTC_GPIO_MODE_INPUT_ONLY);
    rtc_gpio_pulldown_dis(static_cast<gpio_num_t>(PIN_BTN_BOOT));
    rtc_gpio_pullup_en(static_cast<gpio_num_t>(PIN_BTN_BOOT));
    esp_sleep_pd_config(ESP_PD_DOMAIN_RTC_PERIPH, ESP_PD_OPTION_ON);
    esp_sleep_enable_ext0_wakeup(static_cast<gpio_num_t>(PIN_BTN_BOOT), 0);

    Serial.flush();
    esp_deep_sleep_start();
}

bool PowerManager::enterLightSleepForS3Wake() {
    Serial.println("[POWER] Entering light sleep (wake on S3 INT GPIO 38 or BOOT GPIO 0)...");
    driveBacklightHardOff();

    pinMode(PIN_PCA9535_INT, INPUT_PULLUP);
    pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
    const uint32_t waitStart = millis();
    while (digitalRead(PIN_BTN_BOOT) == LOW && (millis() - waitStart) < 1500) delay(10);

    const bool s3IntIdleHigh = (digitalRead(PIN_PCA9535_INT) == HIGH);
    if (s3IntIdleHigh) {
        gpio_wakeup_enable(static_cast<gpio_num_t>(PIN_PCA9535_INT), GPIO_INTR_LOW_LEVEL);
    } else {
        Serial.println("[POWER] Warning: PCA9535 INT is LOW; using BOOT GPIO 0 wake only to prevent rewake.");
    }
    gpio_wakeup_enable(static_cast<gpio_num_t>(PIN_BTN_BOOT), GPIO_INTR_LOW_LEVEL);
    esp_sleep_enable_gpio_wakeup();

    Serial.flush();
    esp_light_sleep_start();

    if (s3IntIdleHigh) {
        gpio_wakeup_disable(static_cast<gpio_num_t>(PIN_PCA9535_INT));
    }
    gpio_wakeup_disable(static_cast<gpio_num_t>(PIN_BTN_BOOT));
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
    attachBacklightPwm();
    _autoDimState = AUTODIM_ACTIVE;
    writeBacklightPwm(_frontlight);
    Serial.println("[POWER] Woke from light sleep.");
    return true;
}

String PowerManager::describeLauncherTarget() const {
    esp_partition_t target = {};
    if (!findLauncherTarget(false, target)) {
        return "No launcher slot found (restarting)";
    }
    const char *kind = "ota";
    const char *method = "Restart";
    if (target.subtype == ESP_PARTITION_SUBTYPE_APP_TEST) {
        kind = "test";
        method = "DeepSleep";
    } else if (target.subtype == ESP_PARTITION_SUBTYPE_APP_FACTORY) {
        kind = "factory";
        method = "DeepSleep";
    }
    return "Slot: " + String(target.label) + " (" + kind + ") -> " + method;
}

void PowerManager::rebootToLauncher() {
    esp_partition_t targetCopy = {};
    const bool found = findLauncherTarget(true, targetCopy);

    if (found && targetCopy.subtype == ESP_PARTITION_SUBTYPE_APP_TEST) {
        Serial.printf("[POWER] Rebooting to Launcher test slot '%s' (0x%06X) via deep-sleep timer.\n",
                      targetCopy.label, static_cast<unsigned int>(targetCopy.address));
        applyFrontlightRaw(0, 0);
        driveBacklightHardOff();
        rebootViaDeepSleepTimer();
        esp_restart();
        return;
    }

    if (found) {
        const esp_partition_t *partPtr = esp_partition_find_first(ESP_PARTITION_TYPE_APP, targetCopy.subtype, targetCopy.label);
        const esp_partition_t *bootTarget = partPtr ? partPtr : &targetCopy;
        const esp_err_t rc = esp_ota_set_boot_partition(bootTarget);
        if (rc == ESP_OK) {
            Serial.printf("[POWER] Boot partition switched to '%s' (0x%06X).\n",
                          bootTarget->label, static_cast<unsigned int>(bootTarget->address));
        } else {
            Serial.printf("[POWER] esp_ota_set_boot_partition('%s') failed: %s\n",
                          bootTarget->label, esp_err_to_name(rc));
        }
        if (targetCopy.subtype == ESP_PARTITION_SUBTYPE_APP_FACTORY) {
            applyFrontlightRaw(0, 0);
            driveBacklightHardOff();
            rebootViaDeepSleepTimer();
            esp_restart();
            return;
        }
    } else {
        Serial.println("[POWER] Warning: no alternate valid app partition found; restarting current slot.");
    }

    applyFrontlightRaw(0, 0);
    Serial.flush();
    esp_restart();
}
