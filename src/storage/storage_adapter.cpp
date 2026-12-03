#include "storage_adapter.h"
#include "../config/hardware_pins.h"
#include "../config/app_config.h"
#include "../config/ui_config.h"
#include <FS.h>
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>

StorageAdapter Storage;
static Preferences prefs;

StorageAdapter::StorageAdapter() : _isSD(false) {}

bool StorageAdapter::begin() {
    // De-assert both CS lines sharing the SPI bus before SD probe
    pinMode(PIN_LORA_CS, OUTPUT);
    digitalWrite(PIN_LORA_CS, HIGH);
    pinMode(PIN_SD_CS, OUTPUT);
    digitalWrite(PIN_SD_CS, HIGH);

    SPI.begin(PIN_SPI_SCLK, PIN_SPI_MISO, PIN_SPI_MOSI, PIN_SD_CS);
    if (SD.begin(PIN_SD_CS, SPI, SD_SPI_FREQ_HZ)) {
        Serial.println("[STORAGE] MicroSD Card mounted successfully.");
        _isSD = true;
        return true;
    }

    Serial.println("[STORAGE] SD card not detected, mounting LittleFS internal flash...");
    if (!LittleFS.begin(true)) {
        Serial.println("[STORAGE] Failed to mount LittleFS!");
        _isSD = false;
        return false;
    }

    Serial.println("[STORAGE] LittleFS internal flash mounted.");
    _isSD = false;
    return true;
}

bool StorageAdapter::readQueueJson(String &outJson) {
    fs::FS &fsRef = _isSD ? static_cast<fs::FS &>(SD) : static_cast<fs::FS &>(LittleFS);
    if (!fsRef.exists(STORAGE_QUEUE_FILE)) {
        return false;
    }

    File file = fsRef.open(STORAGE_QUEUE_FILE, FILE_READ);
    if (!file) {
        return false;
    }

    outJson = file.readString();
    file.close();
    return outJson.length() > 0;
}

bool StorageAdapter::writeQueueJson(const String &json) {
    fs::FS &fsRef = _isSD ? static_cast<fs::FS &>(SD) : static_cast<fs::FS &>(LittleFS);
    File file = fsRef.open(STORAGE_QUEUE_FILE, FILE_WRITE);
    if (!file) {
        Serial.println("[STORAGE] Error: Cannot open file for writing: " STORAGE_QUEUE_FILE);
        return false;
    }

    const size_t written = file.print(json);
    file.close();

    if (written == 0) {
        Serial.println("[STORAGE] Error: Failed writing JSON to storage");
        return false;
    }

    Serial.printf("[STORAGE] Saved data (%u bytes) to %s\n",
                  static_cast<unsigned int>(written),
                  _isSD ? "SD Card" : "LittleFS");
    return true;
}

int StorageAdapter::loadActiveIndex() {
    prefs.begin(PREFS_NAMESPACE, true);
    int idx = prefs.getInt(PREFS_KEY_ACTIVE_IDX, 0);
    prefs.end();
    return idx;
}

void StorageAdapter::saveActiveIndex(int index) {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putInt(PREFS_KEY_ACTIVE_IDX, index);
    prefs.end();
}

bool StorageAdapter::loadWifiCredentials(String &ssid, String &pass) {
    prefs.begin(PREFS_NAMESPACE, true);
    ssid = prefs.isKey(PREFS_KEY_STA_SSID) ? prefs.getString(PREFS_KEY_STA_SSID, "") : "";
    pass = prefs.isKey(PREFS_KEY_STA_PASS) ? prefs.getString(PREFS_KEY_STA_PASS, "") : "";
    prefs.end();
    ssid.trim();
    return ssid.length() > 0;
}

void StorageAdapter::saveWifiCredentials(const String &ssid, const String &pass) {
    String cleanSsid = ssid;
    cleanSsid.trim();
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putString(PREFS_KEY_STA_SSID, cleanSsid);
    prefs.putString(PREFS_KEY_STA_PASS, pass);
    prefs.end();
    Serial.printf("[STORAGE] Saved Wi-Fi STA credentials for SSID: %s\n", cleanSsid.c_str());
}

void StorageAdapter::clearWifiCredentials() {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.remove(PREFS_KEY_STA_SSID);
    prefs.remove(PREFS_KEY_STA_PASS);
    prefs.end();
    Serial.println("[STORAGE] Cleared saved Wi-Fi STA credentials.");
}

bool StorageAdapter::loadSleepEnabled() {
    prefs.begin(PREFS_NAMESPACE, true);
    bool en = prefs.getBool(PREFS_KEY_SLEEP_EN, true);
    prefs.end();
    return en;
}

void StorageAdapter::saveSleepEnabled(bool enabled) {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putBool(PREFS_KEY_SLEEP_EN, enabled);
    prefs.end();
}

uint8_t StorageAdapter::loadFrontlight() {
    prefs.begin(PREFS_NAMESPACE, true);
    uint8_t lvl = prefs.getUChar(PREFS_KEY_FRONTLIGHT, DEFAULT_FRONTLIGHT);
    prefs.end();
    return lvl;
}

void StorageAdapter::saveFrontlight(uint8_t level) {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putUChar(PREFS_KEY_FRONTLIGHT, level);
    prefs.end();
}

uint8_t StorageAdapter::loadLastOnLightPct() {
    prefs.begin(PREFS_NAMESPACE, true);
    uint8_t pct = prefs.getUChar(PREFS_KEY_LIGHT_LAST, FRONTLIGHT_DEFAULT_ON_PCT);
    prefs.end();
    pct = static_cast<uint8_t>(constrain(static_cast<int>(pct), FRONTLIGHT_STEP_PCT, 100));
    pct = static_cast<uint8_t>(((pct + FRONTLIGHT_STEP_PCT / 2) / FRONTLIGHT_STEP_PCT) * FRONTLIGHT_STEP_PCT);
    return constrain(pct, FRONTLIGHT_STEP_PCT, 100);
}

void StorageAdapter::saveLastOnLightPct(uint8_t pct) {
    uint8_t clean = static_cast<uint8_t>(constrain(static_cast<int>(pct), FRONTLIGHT_STEP_PCT, 100));
    clean = static_cast<uint8_t>(((clean + FRONTLIGHT_STEP_PCT / 2) / FRONTLIGHT_STEP_PCT) * FRONTLIGHT_STEP_PCT);
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putUChar(PREFS_KEY_LIGHT_LAST, constrain(clean, FRONTLIGHT_STEP_PCT, 100));
    prefs.end();
}
