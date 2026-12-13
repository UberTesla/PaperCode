#pragma once

#include <Arduino.h>
#include <FS.h>
#include <vector>
#include "../config/app_config.h"
#include "../config/ui_config.h"

struct SavedWifiNetwork {
    String ssid;
    String pass;
};

struct PersistedSettings {
    int activeIndex;
    bool sleepEnabled;
    bool autoDimEnabled;
    bool s3WakeEnabled;
    uint8_t frontlight;
    uint8_t lightPresets[LIGHT_PRESET_COUNT];
    uint8_t lightSlot;
    std::vector<SavedWifiNetwork> wifiNetworks;

    PersistedSettings()
        : activeIndex(0),
          sleepEnabled(true),
          autoDimEnabled(DEFAULT_AUTO_DIM_EN),
          s3WakeEnabled(false),
          frontlight(DEFAULT_FRONTLIGHT),
          lightPresets{DEFAULT_LIGHT_PRESET_1, DEFAULT_LIGHT_PRESET_2, DEFAULT_LIGHT_PRESET_3},
          lightSlot(0) {}
};

namespace SettingsFile {

uint8_t snapLightPresetPct(int pct);
bool load(fs::FS &fs, PersistedSettings &out);
bool save(fs::FS &fs, const PersistedSettings &settings);
String buildBackupJson(const String &queueJson, const PersistedSettings &settings,
                       bool includeSettings, bool includeWifi);
bool applySettingsFromBackupJson(const String &backupJson, PersistedSettings &ioSettings);

}  // namespace SettingsFile
