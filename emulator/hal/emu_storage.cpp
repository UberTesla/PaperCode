#ifdef PAPERCODE_EMULATOR

#include "storage/storage_adapter.h"
#include "config/app_config.h"
#include <ArduinoJson.h>
#include <map>
#include <string>

StorageAdapter Storage;

namespace {

class EmuMemFs : public fs::FS {
public:
    bool exists(const char *path) const override {
        if (!path) return false;
        return _files.find(std::string(path)) != _files.end();
    }

    File open(const char *path, const char *mode = FILE_READ) override {
        if (!path) return File();
        const bool writable = (mode != nullptr && std::strcmp(mode, FILE_WRITE) == 0);
        const std::string key(path);
        if (writable) {
            return File(key, &_files[key], true);
        }
        auto it = _files.find(key);
        if (it == _files.end()) return File();
        return File(it->first, &it->second, false);
    }

    void clear() { _files.clear(); }
    void setFile(const char *path, const std::string &content) { _files[std::string(path)] = content; }
    bool getFile(const char *path, std::string &out) const {
        auto it = _files.find(std::string(path));
        if (it == _files.end()) return false;
        out = it->second;
        return true;
    }

private:
    std::map<std::string, std::string> _files;
};

EmuMemFs memFs;

}  // namespace

StorageAdapter::StorageAdapter() : _isSD(true), _mounted(true), _cacheReady(true) {}

fs::FS &StorageAdapter::activeFs() const {
    return memFs;
}

bool StorageAdapter::begin() {
    _isSD = true;
    _mounted = true;
    if (SettingsFile::load(memFs, _cache)) {
        _cacheReady = true;
    } else {
        _cacheReady = true;
        persistSettingsFile();
    }
    return true;
}

void StorageAdapter::loadCacheFromNvs() { _cacheReady = true; }
void StorageAdapter::persistSettingsFile() { if (_mounted) SettingsFile::save(memFs, _cache); }

bool StorageAdapter::readQueueJson(String &outJson) {
    if (!memFs.exists(STORAGE_QUEUE_FILE)) return false;
    File f = memFs.open(STORAGE_QUEUE_FILE, FILE_READ);
    if (!f) return false;
    outJson = f.readString();
    f.close();
    return outJson.length() > 0;
}

bool StorageAdapter::writeQueueJson(const String &json) {
    File f = memFs.open(STORAGE_QUEUE_FILE, FILE_WRITE);
    if (!f) return false;
    const size_t n = f.print(json);
    f.close();
    return n > 0;
}

int StorageAdapter::loadActiveIndex() { return _cache.activeIndex; }
void StorageAdapter::saveActiveIndex(int index) { _cache.activeIndex = index; persistSettingsFile(); }

std::vector<SavedWifiNetwork> StorageAdapter::loadSavedWifiNetworks() { return _cache.wifiNetworks; }
bool StorageAdapter::hasSavedWifiNetworks() { return !_cache.wifiNetworks.empty(); }

bool StorageAdapter::saveWifiNetwork(const String &ssid, const String &pass) {
    String clean = ssid;
    clean.trim();
    if (clean.length() == 0) return false;
    std::vector<SavedWifiNetwork> updated = {{clean, pass}};
    for (const auto &net : _cache.wifiNetworks) {
        if (net.ssid != clean && updated.size() < WIFI_MAX_SAVED_NETWORKS) updated.push_back(net);
    }
    _cache.wifiNetworks = updated;
    persistSettingsFile();
    return true;
}

bool StorageAdapter::removeWifiNetwork(const String &ssid) {
    String clean = ssid;
    clean.trim();
    bool removed = false;
    for (size_t i = _cache.wifiNetworks.size(); i > 0; i--) {
        if (_cache.wifiNetworks[i - 1].ssid == clean) {
            _cache.wifiNetworks.erase(_cache.wifiNetworks.begin() + static_cast<ptrdiff_t>(i - 1));
            removed = true;
        }
    }
    if (removed) persistSettingsFile();
    return removed;
}

bool StorageAdapter::findSavedWifiPassword(const String &ssid, String &outPass) {
    String clean = ssid;
    clean.trim();
    for (const auto &net : _cache.wifiNetworks) {
        if (net.ssid == clean) { outPass = net.pass; return true; }
    }
    outPass = "";
    return false;
}

bool StorageAdapter::loadWifiCredentials(String &ssid, String &pass) {
    if (_cache.wifiNetworks.empty()) { ssid = ""; pass = ""; return false; }
    ssid = _cache.wifiNetworks[0].ssid;
    pass = _cache.wifiNetworks[0].pass;
    return true;
}

void StorageAdapter::saveWifiCredentials(const String &ssid, const String &pass) { saveWifiNetwork(ssid, pass); }
void StorageAdapter::clearWifiCredentials() { _cache.wifiNetworks.clear(); persistSettingsFile(); }

bool StorageAdapter::loadSleepEnabled() { return _cache.sleepEnabled; }
void StorageAdapter::saveSleepEnabled(bool enabled) { _cache.sleepEnabled = enabled; persistSettingsFile(); }

bool StorageAdapter::loadAutoDimEnabled() { return _cache.autoDimEnabled; }
void StorageAdapter::saveAutoDimEnabled(bool enabled) { _cache.autoDimEnabled = enabled; persistSettingsFile(); }

bool StorageAdapter::loadS3WakeEnabled() { return _cache.s3WakeEnabled; }
void StorageAdapter::saveS3WakeEnabled(bool enabled) { _cache.s3WakeEnabled = enabled; persistSettingsFile(); }

uint8_t StorageAdapter::loadFrontlight() { return _cache.frontlight; }
void StorageAdapter::saveFrontlight(uint8_t level) { _cache.frontlight = level; persistSettingsFile(); }

void StorageAdapter::loadLightPresets(uint8_t outPresets[LIGHT_PRESET_COUNT]) {
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) outPresets[i] = _cache.lightPresets[i];
}

void StorageAdapter::saveLightPresets(const uint8_t presets[LIGHT_PRESET_COUNT]) {
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) _cache.lightPresets[i] = SettingsFile::snapLightPresetPct(presets[i]);
    persistSettingsFile();
}

uint8_t StorageAdapter::loadLightSlot() { return _cache.lightSlot; }
void StorageAdapter::saveLightSlot(uint8_t slot) {
    _cache.lightSlot = (slot <= LIGHT_PRESET_COUNT) ? slot : 0;
    persistSettingsFile();
}

String StorageAdapter::exportBackupJson(const String &queueJson, bool includeSettings, bool includeWifi) {
    return SettingsFile::buildBackupJson(queueJson, _cache, includeSettings, includeWifi);
}

bool StorageAdapter::exportBackupToFile(const String &queueJson, bool includeSettings) {
    const String payload = exportBackupJson(queueJson, includeSettings, true);
    File f = memFs.open(STORAGE_BACKUP_FILE, FILE_WRITE);
    if (!f) return false;
    const size_t n = f.print(payload);
    f.close();
    return n > 0;
}

bool StorageAdapter::readBackupFromFile(String &outJson) {
    if (!memFs.exists(STORAGE_BACKUP_FILE)) return false;
    File f = memFs.open(STORAGE_BACKUP_FILE, FILE_READ);
    if (!f) return false;
    outJson = f.readString();
    f.close();
    return outJson.length() > 0;
}

bool StorageAdapter::hasBackupFile() { return memFs.exists(STORAGE_BACKUP_FILE); }

bool StorageAdapter::importSettingsFromBackupJson(const String &jsonStr) {
    if (!SettingsFile::applySettingsFromBackupJson(jsonStr, _cache)) return false;
    persistSettingsFile();
    return true;
}

std::string emuExportStateJson() {
    JsonDocument doc;
    std::string raw;
    if (memFs.getFile(STORAGE_QUEUE_FILE, raw)) doc["queue"] = raw;
    if (memFs.getFile(STORAGE_SETTINGS_FILE, raw)) doc["settings"] = raw;
    if (memFs.getFile(STORAGE_BACKUP_FILE, raw)) doc["backup"] = raw;
    String out;
    serializeJson(doc, out);
    return std::string(out.c_str());
}

void emuImportStateJson(const char *json) {
    if (!json || !json[0]) return;
    JsonDocument doc;
    if (deserializeJson(doc, json) || !doc.is<JsonObject>()) return;
    memFs.clear();
    if (doc["queue"].is<const char *>()) memFs.setFile(STORAGE_QUEUE_FILE, doc["queue"].as<const char *>());
    if (doc["settings"].is<const char *>()) memFs.setFile(STORAGE_SETTINGS_FILE, doc["settings"].as<const char *>());
    if (doc["backup"].is<const char *>()) memFs.setFile(STORAGE_BACKUP_FILE, doc["backup"].as<const char *>());
}

#endif  // PAPERCODE_EMULATOR
