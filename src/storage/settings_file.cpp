#include "settings_file.h"
#include <ArduinoJson.h>

namespace SettingsFile {

uint8_t snapLightPresetPct(int pct) {
    const int clamped = constrain(pct, FRONTLIGHT_STEP_PCT, 100);
    const int snapped = ((clamped + FRONTLIGHT_STEP_PCT / 2) / FRONTLIGHT_STEP_PCT) * FRONTLIGHT_STEP_PCT;
    return static_cast<uint8_t>(constrain(snapped, FRONTLIGHT_STEP_PCT, 100));
}

bool load(fs::FS &fs, PersistedSettings &out) {
    if (!fs.exists(STORAGE_SETTINGS_FILE)) return false;
    File file = fs.open(STORAGE_SETTINGS_FILE, FILE_READ);
    if (!file) return false;

    const String raw = file.readString();
    file.close();
    if (raw.length() == 0) return false;

    JsonDocument doc;
    if (deserializeJson(doc, raw) || !doc.is<JsonObject>()) return false;

    PersistedSettings parsed;
    parsed.activeIndex = doc["activeIndex"] | 0;
    parsed.sleepEnabled = doc["sleepEnabled"] | true;
    parsed.autoDimEnabled = doc["autoDimEnabled"] | DEFAULT_AUTO_DIM_EN;
    parsed.s3WakeEnabled = doc["s3WakeEnabled"] | false;
    parsed.frontlight = static_cast<uint8_t>(constrain(doc["frontlight"] | DEFAULT_FRONTLIGHT, 0, 255));
    const int slot = doc["lightSlot"] | 0;
    parsed.lightSlot = static_cast<uint8_t>((slot >= 0 && slot <= LIGHT_PRESET_COUNT) ? slot : 0);

    if (doc["lightPresets"].is<JsonArray>()) {
        JsonArray lp = doc["lightPresets"].as<JsonArray>();
        for (size_t i = 0; i < LIGHT_PRESET_COUNT && i < lp.size(); i++) {
            parsed.lightPresets[i] = snapLightPresetPct(lp[i] | parsed.lightPresets[i]);
        }
    }

    if (doc["wifiNetworks"].is<JsonArray>()) {
        for (JsonVariant v : doc["wifiNetworks"].as<JsonArray>()) {
            String s = v["s"] | "";
            s.trim();
            if (s.length() == 0) continue;
            parsed.wifiNetworks.push_back({s, String(v["p"] | "")});
            if (parsed.wifiNetworks.size() >= WIFI_MAX_SAVED_NETWORKS) break;
        }
    }

    out = parsed;
    Serial.printf("[STORAGE] Loaded settings from %s\n", STORAGE_SETTINGS_FILE);
    return true;
}

bool save(fs::FS &fs, const PersistedSettings &settings) {
    JsonDocument doc;
    doc["activeIndex"] = settings.activeIndex;
    doc["sleepEnabled"] = settings.sleepEnabled;
    doc["autoDimEnabled"] = settings.autoDimEnabled;
    doc["s3WakeEnabled"] = settings.s3WakeEnabled;
    doc["frontlight"] = settings.frontlight;
    doc["lightSlot"] = settings.lightSlot;

    JsonArray lp = doc["lightPresets"].to<JsonArray>();
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) {
        lp.add(snapLightPresetPct(settings.lightPresets[i]));
    }

    JsonArray nets = doc["wifiNetworks"].to<JsonArray>();
    for (const auto &net : settings.wifiNetworks) {
        JsonObject o = nets.add<JsonObject>();
        o["s"] = net.ssid;
        o["p"] = net.pass;
    }

    String json;
    serializeJson(doc, json);

    File file = fs.open(STORAGE_SETTINGS_FILE, FILE_WRITE);
    if (!file) {
        Serial.println("[STORAGE] Error: Cannot open settings file for writing: " STORAGE_SETTINGS_FILE);
        return false;
    }
    const size_t written = file.print(json);
    file.close();
    return written > 0;
}

}  // namespace SettingsFile
