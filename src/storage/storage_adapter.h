#pragma once

#include <Arduino.h>
#include <vector>

struct SavedWifiNetwork {
    String ssid;
    String pass;
};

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

    bool loadS3WakeEnabled();
    void saveS3WakeEnabled(bool enabled);

    uint8_t loadFrontlight();
    void saveFrontlight(uint8_t level);

    void loadLightPresets(uint8_t outPresets[3]);
    void saveLightPresets(const uint8_t presets[3]);
    uint8_t loadLightSlot();
    void saveLightSlot(uint8_t slot);

    bool isSDCard() const { return _isSD; }

private:
    bool _isSD;
};

extern StorageAdapter Storage;
