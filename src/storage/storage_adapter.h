#pragma once

#include <Arduino.h>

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

    bool loadSleepEnabled();
    void saveSleepEnabled(bool enabled);

    uint8_t loadFrontlight();
    void saveFrontlight(uint8_t level);

    uint8_t loadLastOnLightPct();
    void saveLastOnLightPct(uint8_t pct);

    bool isSDCard() const { return _isSD; }

private:
    bool _isSD;
};

extern StorageAdapter Storage;
