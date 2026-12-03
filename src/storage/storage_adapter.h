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

    bool isSDCard() const { return _isSD; }

private:
    bool _isSD;
};

extern StorageAdapter Storage;
