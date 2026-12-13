#pragma once

#include <Arduino.h>
#include <FS.h>
#include <vector>
#include "settings_file.h"

class StorageAdapter {
public:
    StorageAdapter();
    bool begin();

    bool readQueueJson(String &outJson);
    bool writeQueueJson(const String &json);

    int loadActiveIndex();
    void saveActiveIndex(int index);

    bool loadWifiCredentials(String &ssid, String &pass);
    void saveWifiCredentials(const String &ssid, const String &pass);
    void clearWifiCredentials();

    std::vector<SavedWifiNetwork> loadSavedWifiNetworks();
    bool hasSavedWifiNetworks();
    bool saveWifiNetwork(const String &ssid, const String &pass);
    bool removeWifiNetwork(const String &ssid);
    bool findSavedWifiPassword(const String &ssid, String &outPass);

    bool loadSleepEnabled();
    void saveSleepEnabled(bool enabled);

    bool loadAutoDimEnabled();
    void saveAutoDimEnabled(bool enabled);

    bool loadS3WakeEnabled();
    void saveS3WakeEnabled(bool enabled);

    uint8_t loadFrontlight();
    void saveFrontlight(uint8_t level);

    void loadLightPresets(uint8_t outPresets[LIGHT_PRESET_COUNT]);
    void saveLightPresets(const uint8_t presets[LIGHT_PRESET_COUNT]);
    uint8_t loadLightSlot();
    void saveLightSlot(uint8_t slot);

    String exportBackupJson(const String &queueJson, bool includeSettings, bool includeWifi = false);
    bool exportBackupToFile(const String &queueJson, bool includeSettings = true);
    bool readBackupFromFile(String &outJson);
    bool hasBackupFile();
    bool importSettingsFromBackupJson(const String &jsonStr);

    bool isSDCard() const { return _isSD; }
    bool isMounted() const { return _mounted; }
    const char *storageLabel() const { return _isSD ? "SD" : (_mounted ? "Flash" : "None"); }

private:
    bool _isSD;
    bool _mounted;
    bool _cacheReady;
    PersistedSettings _cache;

    fs::FS &activeFs() const;
    void loadCacheFromNvs();
    void persistSettingsFile();
};

extern StorageAdapter Storage;
