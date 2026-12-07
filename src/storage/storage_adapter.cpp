#include "storage_adapter.h"
#include "../config/hardware_pins.h"
#include "../config/app_config.h"
#include "../config/ui_config.h"
#include <ArduinoJson.h>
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

namespace {

void persistWifiList(const std::vector<SavedWifiNetwork> &nets) {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const auto &net : nets) {
        JsonObject obj = arr.add<JsonObject>();
        obj["s"] = net.ssid;
        obj["p"] = net.pass;
    }
    String json;
    serializeJson(doc, json);
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putString(PREFS_KEY_WIFI_LIST, json);
    if (nets.empty()) {
        prefs.remove(PREFS_KEY_STA_SSID);
        prefs.remove(PREFS_KEY_STA_PASS);
    } else {
        prefs.putString(PREFS_KEY_STA_SSID, nets[0].ssid);
        prefs.putString(PREFS_KEY_STA_PASS, nets[0].pass);
    }
    prefs.end();
}

}  // namespace

std::vector<SavedWifiNetwork> StorageAdapter::loadSavedWifiNetworks() {
    std::vector<SavedWifiNetwork> nets;
    prefs.begin(PREFS_NAMESPACE, true);
    const String json = prefs.isKey(PREFS_KEY_WIFI_LIST) ? prefs.getString(PREFS_KEY_WIFI_LIST, "") : "";
    const String legSsid = prefs.isKey(PREFS_KEY_STA_SSID) ? prefs.getString(PREFS_KEY_STA_SSID, "") : "";
    const String legPass = prefs.isKey(PREFS_KEY_STA_PASS) ? prefs.getString(PREFS_KEY_STA_PASS, "") : "";
    prefs.end();

    if (json.length() > 0) {
        JsonDocument doc;
        if (!deserializeJson(doc, json) && doc.is<JsonArray>()) {
            for (JsonVariant v : doc.as<JsonArray>()) {
                String s = v["s"] | "";
                s.trim();
                if (s.length() == 0) continue;
                nets.push_back({s, String(v["p"] | "")});
                if (nets.size() >= WIFI_MAX_SAVED_NETWORKS) break;
            }
        }
    } else {
        String cleanLegacy = legSsid;
        cleanLegacy.trim();
        if (cleanLegacy.length() > 0) {
            nets.push_back({cleanLegacy, legPass});
            persistWifiList(nets);
        }
    }
    return nets;
}

bool StorageAdapter::hasSavedWifiNetworks() {
    return !loadSavedWifiNetworks().empty();
}

bool StorageAdapter::saveWifiNetwork(const String &ssid, const String &pass) {
    String cleanSsid = ssid;
    cleanSsid.trim();
    if (cleanSsid.length() == 0) return false;

    std::vector<SavedWifiNetwork> existing = loadSavedWifiNetworks();
    std::vector<SavedWifiNetwork> updated;
    updated.push_back({cleanSsid, pass});
    for (const auto &net : existing) {
        if (net.ssid != cleanSsid && updated.size() < WIFI_MAX_SAVED_NETWORKS) {
            updated.push_back(net);
        }
    }
    persistWifiList(updated);
    Serial.printf("[STORAGE] Saved Wi-Fi network '%s' (%u total).\n",
                  cleanSsid.c_str(), static_cast<unsigned int>(updated.size()));
    return true;
}

bool StorageAdapter::removeWifiNetwork(const String &ssid) {
    String cleanSsid = ssid;
    cleanSsid.trim();
    if (cleanSsid.length() == 0) return false;

    std::vector<SavedWifiNetwork> nets = loadSavedWifiNetworks();
    bool removed = false;
    for (size_t i = nets.size(); i > 0; i--) {
        if (nets[i - 1].ssid == cleanSsid) {
            nets.erase(nets.begin() + static_cast<ptrdiff_t>(i - 1));
            removed = true;
        }
    }
    if (removed) {
        persistWifiList(nets);
        Serial.printf("[STORAGE] Removed saved Wi-Fi '%s' (%u remaining).\n",
                      cleanSsid.c_str(), static_cast<unsigned int>(nets.size()));
    }
    return removed;
}

bool StorageAdapter::findSavedWifiPassword(const String &ssid, String &outPass) {
    String cleanSsid = ssid;
    cleanSsid.trim();
    for (const auto &net : loadSavedWifiNetworks()) {
        if (net.ssid == cleanSsid) {
            outPass = net.pass;
            return true;
        }
    }
    outPass = "";
    return false;
}

bool StorageAdapter::loadWifiCredentials(String &ssid, String &pass) {
    const auto nets = loadSavedWifiNetworks();
    if (nets.empty()) { ssid = ""; pass = ""; return false; }
    ssid = nets[0].ssid;
    pass = nets[0].pass;
    return true;
}

void StorageAdapter::saveWifiCredentials(const String &ssid, const String &pass) {
    saveWifiNetwork(ssid, pass);
}

void StorageAdapter::clearWifiCredentials() {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.remove(PREFS_KEY_STA_SSID);
    prefs.remove(PREFS_KEY_STA_PASS);
    prefs.remove(PREFS_KEY_WIFI_LIST);
    prefs.end();
    Serial.println("[STORAGE] Cleared all saved Wi-Fi credentials.");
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

bool StorageAdapter::loadS3WakeEnabled() {
    prefs.begin(PREFS_NAMESPACE, true);
    bool en = prefs.getBool(PREFS_KEY_S3_WAKE, false);
    prefs.end();
    return en;
}

void StorageAdapter::saveS3WakeEnabled(bool enabled) {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putBool(PREFS_KEY_S3_WAKE, enabled);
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

namespace {

uint8_t snapPresetPct(uint8_t pct) {
    const int clamped = constrain(static_cast<int>(pct), FRONTLIGHT_STEP_PCT, 100);
    const int snapped = ((clamped + FRONTLIGHT_STEP_PCT / 2) / FRONTLIGHT_STEP_PCT) * FRONTLIGHT_STEP_PCT;
    return static_cast<uint8_t>(constrain(snapped, FRONTLIGHT_STEP_PCT, 100));
}

}  // namespace

void StorageAdapter::loadLightPresets(uint8_t outPresets[LIGHT_PRESET_COUNT]) {
    prefs.begin(PREFS_NAMESPACE, true);
    outPresets[0] = snapPresetPct(prefs.getUChar(PREFS_KEY_LIGHT_P1, DEFAULT_LIGHT_PRESET_1));
    outPresets[1] = snapPresetPct(prefs.getUChar(PREFS_KEY_LIGHT_P2, DEFAULT_LIGHT_PRESET_2));
    outPresets[2] = snapPresetPct(prefs.getUChar(PREFS_KEY_LIGHT_P3, DEFAULT_LIGHT_PRESET_3));
    prefs.end();
}

void StorageAdapter::saveLightPresets(const uint8_t presets[LIGHT_PRESET_COUNT]) {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putUChar(PREFS_KEY_LIGHT_P1, snapPresetPct(presets[0]));
    prefs.putUChar(PREFS_KEY_LIGHT_P2, snapPresetPct(presets[1]));
    prefs.putUChar(PREFS_KEY_LIGHT_P3, snapPresetPct(presets[2]));
    prefs.end();
}

uint8_t StorageAdapter::loadLightSlot() {
    prefs.begin(PREFS_NAMESPACE, true);
    uint8_t slot = prefs.getUChar(PREFS_KEY_LIGHT_SLOT, 0);
    prefs.end();
    return (slot <= LIGHT_PRESET_COUNT) ? slot : 0;
}

void StorageAdapter::saveLightSlot(uint8_t slot) {
    prefs.begin(PREFS_NAMESPACE, false);
    prefs.putUChar(PREFS_KEY_LIGHT_SLOT, (slot <= LIGHT_PRESET_COUNT) ? slot : 0);
    prefs.end();
}
