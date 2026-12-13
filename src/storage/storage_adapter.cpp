#include "storage_adapter.h"
#include "../config/hardware_pins.h"
#include "../config/app_config.h"
#include "../config/ui_config.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <SD.h>
#include <SPI.h>
#include <Preferences.h>

StorageAdapter Storage;
static Preferences prefs;

namespace {

template <typename Fn>
void withPrefsWrite(Fn fn) {
    prefs.begin(PREFS_NAMESPACE, false);
    fn(prefs);
    prefs.end();
}

void writeWifiListToPrefs(const std::vector<SavedWifiNetwork> &nets) {
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (const auto &net : nets) {
        JsonObject obj = arr.add<JsonObject>();
        obj["s"] = net.ssid;
        obj["p"] = net.pass;
    }
    String json;
    serializeJson(doc, json);
    withPrefsWrite([&](Preferences &p) {
        p.putString(PREFS_KEY_WIFI_LIST, json);
        if (nets.empty()) { p.remove(PREFS_KEY_STA_SSID); p.remove(PREFS_KEY_STA_PASS); }
        else { p.putString(PREFS_KEY_STA_SSID, nets[0].ssid); p.putString(PREFS_KEY_STA_PASS, nets[0].pass); }
    });
}

bool tryMountSdAtFreq(uint32_t freqHz) {
    SD.end();
    digitalWrite(PIN_LORA_CS, HIGH);
    digitalWrite(PIN_SD_CS, HIGH);
    delay(SD_SPI_SETTLE_MS);
    return SD.begin(PIN_SD_CS, SPI, freqHz);
}

}  // namespace

StorageAdapter::StorageAdapter() : _isSD(false), _mounted(false), _cacheReady(false) {}

fs::FS &StorageAdapter::activeFs() const {
    return _isSD ? static_cast<fs::FS &>(SD) : static_cast<fs::FS &>(LittleFS);
}

bool StorageAdapter::begin() {
    pinMode(PIN_LORA_CS, OUTPUT);
    digitalWrite(PIN_LORA_CS, HIGH);
    pinMode(PIN_SD_CS, OUTPUT);
    digitalWrite(PIN_SD_CS, HIGH);
    pinMode(PIN_SPI_MISO, INPUT_PULLUP);
    SPI.end();
    SPI.begin(PIN_SPI_SCLK, PIN_SPI_MISO, PIN_SPI_MOSI, PIN_SD_CS);
    delay(SD_SPI_SETTLE_MS);

    const uint32_t freqs[] = {SD_SPI_INIT_FREQ_HZ, SD_SPI_FALLBACK_FREQ_HZ};
    for (int attempt = 0; attempt < SD_SPI_RETRY_COUNT && !_mounted; attempt++) {
        for (uint32_t freq : freqs) {
            if (tryMountSdAtFreq(freq)) {
                _isSD = true;
                _mounted = true;
                Serial.printf("[STORAGE] MicroSD mounted at %lu Hz.\n", static_cast<unsigned long>(freq));
                break;
            }
        }
    }
    if (!_mounted) {
        SD.end();
        Serial.println("[STORAGE] SD card not detected, mounting LittleFS internal flash...");
        _isSD = false;
        _mounted = LittleFS.begin(true);
        Serial.println(_mounted ? "[STORAGE] LittleFS internal flash mounted."
                                : "[STORAGE] Error: Neither SD nor LittleFS mounted!");
    }
    if (_mounted && SettingsFile::load(activeFs(), _cache)) {
        _cacheReady = true;
    } else {
        loadCacheFromNvs();
        _cacheReady = true;
        if (_mounted) persistSettingsFile();
    }
    return _mounted;
}

void StorageAdapter::loadCacheFromNvs() {
    PersistedSettings nvsData;
    prefs.begin(PREFS_NAMESPACE, true);
    nvsData.activeIndex = prefs.getInt(PREFS_KEY_ACTIVE_IDX, 0);
    nvsData.sleepEnabled = prefs.getBool(PREFS_KEY_SLEEP_EN, true);
    nvsData.autoDimEnabled = prefs.getBool(PREFS_KEY_AUTO_DIM, DEFAULT_AUTO_DIM_EN);
    nvsData.s3WakeEnabled = prefs.getBool(PREFS_KEY_S3_WAKE, false);
    nvsData.frontlight = prefs.getUChar(PREFS_KEY_FRONTLIGHT, DEFAULT_FRONTLIGHT);
    nvsData.lightPresets[0] = SettingsFile::snapLightPresetPct(prefs.getUChar(PREFS_KEY_LIGHT_P1, DEFAULT_LIGHT_PRESET_1));
    nvsData.lightPresets[1] = SettingsFile::snapLightPresetPct(prefs.getUChar(PREFS_KEY_LIGHT_P2, DEFAULT_LIGHT_PRESET_2));
    nvsData.lightPresets[2] = SettingsFile::snapLightPresetPct(prefs.getUChar(PREFS_KEY_LIGHT_P3, DEFAULT_LIGHT_PRESET_3));
    const uint8_t slot = prefs.getUChar(PREFS_KEY_LIGHT_SLOT, 0);
    nvsData.lightSlot = (slot <= LIGHT_PRESET_COUNT) ? slot : 0;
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
                if (s.length() > 0) nvsData.wifiNetworks.push_back({s, String(v["p"] | "")});
                if (nvsData.wifiNetworks.size() >= WIFI_MAX_SAVED_NETWORKS) break;
            }
        }
    } else {
        String cleanLegacy = legSsid;
        cleanLegacy.trim();
        if (cleanLegacy.length() > 0) {
            nvsData.wifiNetworks.push_back({cleanLegacy, legPass});
            writeWifiListToPrefs(nvsData.wifiNetworks);
        }
    }
    _cache = nvsData;
}

void StorageAdapter::persistSettingsFile() { if (_mounted) SettingsFile::save(activeFs(), _cache); }

bool StorageAdapter::readQueueJson(String &outJson) {
    if (!_mounted) return false;
    fs::FS &fsRef = activeFs();
    if (!fsRef.exists(STORAGE_QUEUE_FILE)) return false;
    File file = fsRef.open(STORAGE_QUEUE_FILE, FILE_READ);
    if (!file) return false;
    outJson = file.readString();
    file.close();
    return outJson.length() > 0;
}

bool StorageAdapter::writeQueueJson(const String &json) {
    if (!_mounted) {
        Serial.println("[STORAGE] Error: No storage mounted; cannot save queue.");
        return false;
    }
    File file = activeFs().open(STORAGE_QUEUE_FILE, FILE_WRITE);
    if (!file) {
        Serial.println("[STORAGE] Error: Cannot open file for writing: " STORAGE_QUEUE_FILE);
        return false;
    }
    const size_t written = file.print(json);
    file.close();
    if (written == 0) { Serial.println("[STORAGE] Error: Failed writing JSON to storage"); return false; }
    Serial.printf("[STORAGE] Saved data (%u bytes) to %s\n", static_cast<unsigned int>(written), storageLabel());
    return true;
}

int StorageAdapter::loadActiveIndex() { if (!_cacheReady) loadCacheFromNvs(); return _cache.activeIndex; }
void StorageAdapter::saveActiveIndex(int index) {
    _cache.activeIndex = index;
    withPrefsWrite([index](Preferences &p) { p.putInt(PREFS_KEY_ACTIVE_IDX, index); });
    persistSettingsFile();
}

std::vector<SavedWifiNetwork> StorageAdapter::loadSavedWifiNetworks() {
    if (!_cacheReady) loadCacheFromNvs();
    return _cache.wifiNetworks;
}
bool StorageAdapter::hasSavedWifiNetworks() { return !loadSavedWifiNetworks().empty(); }

bool StorageAdapter::saveWifiNetwork(const String &ssid, const String &pass) {
    String cleanSsid = ssid;
    cleanSsid.trim();
    if (cleanSsid.length() == 0) return false;
    std::vector<SavedWifiNetwork> updated = {{cleanSsid, pass}};
    for (const auto &net : loadSavedWifiNetworks()) {
        if (net.ssid != cleanSsid && updated.size() < WIFI_MAX_SAVED_NETWORKS) updated.push_back(net);
    }
    _cache.wifiNetworks = updated;
    writeWifiListToPrefs(updated);
    persistSettingsFile();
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
        if (nets[i - 1].ssid == cleanSsid) { nets.erase(nets.begin() + static_cast<ptrdiff_t>(i - 1)); removed = true; }
    }
    if (removed) {
        _cache.wifiNetworks = nets;
        writeWifiListToPrefs(nets);
        persistSettingsFile();
        Serial.printf("[STORAGE] Removed saved Wi-Fi '%s' (%u remaining).\n",
                      cleanSsid.c_str(), static_cast<unsigned int>(nets.size()));
    }
    return removed;
}

bool StorageAdapter::findSavedWifiPassword(const String &ssid, String &outPass) {
    String cleanSsid = ssid;
    cleanSsid.trim();
    for (const auto &net : loadSavedWifiNetworks()) {
        if (net.ssid == cleanSsid) { outPass = net.pass; return true; }
    }
    outPass = "";
    return false;
}

bool StorageAdapter::loadWifiCredentials(String &ssid, String &pass) {
    const auto nets = loadSavedWifiNetworks();
    if (nets.empty()) { ssid = ""; pass = ""; return false; }
    ssid = nets[0].ssid; pass = nets[0].pass;
    return true;
}
void StorageAdapter::saveWifiCredentials(const String &ssid, const String &pass) { saveWifiNetwork(ssid, pass); }

void StorageAdapter::clearWifiCredentials() {
    _cache.wifiNetworks.clear();
    withPrefsWrite([](Preferences &p) {
        p.remove(PREFS_KEY_STA_SSID); p.remove(PREFS_KEY_STA_PASS); p.remove(PREFS_KEY_WIFI_LIST);
    });
    persistSettingsFile();
    Serial.println("[STORAGE] Cleared all saved Wi-Fi credentials.");
}

bool StorageAdapter::loadSleepEnabled() { if (!_cacheReady) loadCacheFromNvs(); return _cache.sleepEnabled; }
void StorageAdapter::saveSleepEnabled(bool enabled) {
    _cache.sleepEnabled = enabled;
    withPrefsWrite([enabled](Preferences &p) { p.putBool(PREFS_KEY_SLEEP_EN, enabled); });
    persistSettingsFile();
}

bool StorageAdapter::loadAutoDimEnabled() { if (!_cacheReady) loadCacheFromNvs(); return _cache.autoDimEnabled; }
void StorageAdapter::saveAutoDimEnabled(bool enabled) {
    _cache.autoDimEnabled = enabled;
    withPrefsWrite([enabled](Preferences &p) { p.putBool(PREFS_KEY_AUTO_DIM, enabled); });
    persistSettingsFile();
}

bool StorageAdapter::loadS3WakeEnabled() { if (!_cacheReady) loadCacheFromNvs(); return _cache.s3WakeEnabled; }
void StorageAdapter::saveS3WakeEnabled(bool enabled) {
    _cache.s3WakeEnabled = enabled;
    withPrefsWrite([enabled](Preferences &p) { p.putBool(PREFS_KEY_S3_WAKE, enabled); });
    persistSettingsFile();
}

uint8_t StorageAdapter::loadFrontlight() { if (!_cacheReady) loadCacheFromNvs(); return _cache.frontlight; }
void StorageAdapter::saveFrontlight(uint8_t level) {
    _cache.frontlight = level;
    withPrefsWrite([level](Preferences &p) { p.putUChar(PREFS_KEY_FRONTLIGHT, level); });
    persistSettingsFile();
}

void StorageAdapter::loadLightPresets(uint8_t outPresets[LIGHT_PRESET_COUNT]) {
    if (!_cacheReady) loadCacheFromNvs();
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) outPresets[i] = _cache.lightPresets[i];
}
void StorageAdapter::saveLightPresets(const uint8_t presets[LIGHT_PRESET_COUNT]) {
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) _cache.lightPresets[i] = SettingsFile::snapLightPresetPct(presets[i]);
    withPrefsWrite([this](Preferences &p) {
        p.putUChar(PREFS_KEY_LIGHT_P1, _cache.lightPresets[0]);
        p.putUChar(PREFS_KEY_LIGHT_P2, _cache.lightPresets[1]);
        p.putUChar(PREFS_KEY_LIGHT_P3, _cache.lightPresets[2]);
    });
    persistSettingsFile();
}

uint8_t StorageAdapter::loadLightSlot() { if (!_cacheReady) loadCacheFromNvs(); return _cache.lightSlot; }
void StorageAdapter::saveLightSlot(uint8_t slot) {
    _cache.lightSlot = (slot <= LIGHT_PRESET_COUNT) ? slot : 0;
    withPrefsWrite([this](Preferences &p) { p.putUChar(PREFS_KEY_LIGHT_SLOT, _cache.lightSlot); });
    persistSettingsFile();
}

String StorageAdapter::exportBackupJson(const String &queueJson, bool includeSettings, bool includeWifi) {
    if (!_cacheReady) loadCacheFromNvs();
    return SettingsFile::buildBackupJson(queueJson, _cache, includeSettings, includeWifi);
}

bool StorageAdapter::exportBackupToFile(const String &queueJson, bool includeSettings) {
    if (!_mounted) return false;
    const String payload = exportBackupJson(queueJson, includeSettings, true);
    File file = activeFs().open(STORAGE_BACKUP_FILE, FILE_WRITE);
    if (!file) return false;
    const size_t written = file.print(payload);
    file.close();
    return written > 0;
}

bool StorageAdapter::readBackupFromFile(String &outJson) {
    if (!_mounted || !activeFs().exists(STORAGE_BACKUP_FILE)) return false;
    File file = activeFs().open(STORAGE_BACKUP_FILE, FILE_READ);
    if (!file) return false;
    outJson = file.readString();
    file.close();
    return outJson.length() > 0;
}

bool StorageAdapter::hasBackupFile() {
    return _mounted && activeFs().exists(STORAGE_BACKUP_FILE);
}

bool StorageAdapter::importSettingsFromBackupJson(const String &jsonStr) {
    if (!_cacheReady) loadCacheFromNvs();
    if (!SettingsFile::applySettingsFromBackupJson(jsonStr, _cache)) return false;
    withPrefsWrite([this](Preferences &p) {
        p.putBool(PREFS_KEY_SLEEP_EN, _cache.sleepEnabled);
        p.putBool(PREFS_KEY_AUTO_DIM, _cache.autoDimEnabled);
        p.putBool(PREFS_KEY_S3_WAKE, _cache.s3WakeEnabled);
        p.putUChar(PREFS_KEY_FRONTLIGHT, _cache.frontlight);
        p.putUChar(PREFS_KEY_LIGHT_P1, _cache.lightPresets[0]);
        p.putUChar(PREFS_KEY_LIGHT_P2, _cache.lightPresets[1]);
        p.putUChar(PREFS_KEY_LIGHT_P3, _cache.lightPresets[2]);
        p.putUChar(PREFS_KEY_LIGHT_SLOT, _cache.lightSlot);
    });
    writeWifiListToPrefs(_cache.wifiNetworks);
    persistSettingsFile();
    return true;
}
