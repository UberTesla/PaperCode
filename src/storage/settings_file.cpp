#include "settings_file.h"
#include <ArduinoJson.h>

namespace {

bool applySettingsObject(JsonObjectConst obj, PersistedSettings &io) {
    bool applied = false;
    if (obj["activeIndex"].is<int>()) { io.activeIndex = max(0, obj["activeIndex"].as<int>()); applied = true; }
    if (obj["sleepEnabled"].is<bool>()) { io.sleepEnabled = obj["sleepEnabled"].as<bool>(); applied = true; }
    if (obj["autoDimEnabled"].is<bool>()) { io.autoDimEnabled = obj["autoDimEnabled"].as<bool>(); applied = true; }
    if (obj["s3WakeEnabled"].is<bool>()) { io.s3WakeEnabled = obj["s3WakeEnabled"].as<bool>(); applied = true; }
    else if (obj["s3Wake"].is<bool>()) { io.s3WakeEnabled = obj["s3Wake"].as<bool>(); applied = true; }
    if (obj["frontlight"].is<int>()) {
        io.frontlight = static_cast<uint8_t>(constrain(obj["frontlight"].as<int>(), 0, 255));
        applied = true;
    }
    if (obj["lightSlot"].is<int>()) {
        const int slot = obj["lightSlot"].as<int>();
        io.lightSlot = static_cast<uint8_t>((slot >= 0 && slot <= LIGHT_PRESET_COUNT) ? slot : 0);
        applied = true;
    }
    if (obj["lightPresets"].is<JsonArrayConst>()) {
        JsonArrayConst lp = obj["lightPresets"].as<JsonArrayConst>();
        for (size_t i = 0; i < LIGHT_PRESET_COUNT && i < lp.size(); i++) {
            io.lightPresets[i] = SettingsFile::snapLightPresetPct(lp[i] | io.lightPresets[i]);
        }
        applied = true;
    }
    if (obj["wifiNetworks"].is<JsonArrayConst>()) {
        io.wifiNetworks.clear();
        for (JsonVariantConst v : obj["wifiNetworks"].as<JsonArrayConst>()) {
            String s = v["s"] | "";
            s.trim();
            if (s.length() == 0) continue;
            io.wifiNetworks.push_back({s, String(v["p"] | "")});
            if (io.wifiNetworks.size() >= WIFI_MAX_SAVED_NETWORKS) break;
        }
        applied = true;
    }
    return applied;
}

void writeSettingsObject(JsonObject obj, const PersistedSettings &settings,
                         bool includeActiveIndex, bool includeWifi) {
    if (includeActiveIndex) obj["activeIndex"] = settings.activeIndex;
    obj["sleepEnabled"] = settings.sleepEnabled;
    obj["autoDimEnabled"] = settings.autoDimEnabled;
    obj["s3WakeEnabled"] = settings.s3WakeEnabled;
    obj["frontlight"] = settings.frontlight;
    obj["lightSlot"] = settings.lightSlot;

    JsonArray lp = obj["lightPresets"].to<JsonArray>();
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) {
        lp.add(SettingsFile::snapLightPresetPct(settings.lightPresets[i]));
    }
    if (includeWifi) {
        JsonArray nets = obj["wifiNetworks"].to<JsonArray>();
        for (const auto &net : settings.wifiNetworks) {
            JsonObject o = nets.add<JsonObject>();
            o["s"] = net.ssid;
            o["p"] = net.pass;
        }
    }
}

}  // namespace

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
    applySettingsObject(doc.as<JsonObjectConst>(), parsed);
    out = parsed;
    Serial.printf("[STORAGE] Loaded settings from %s\n", STORAGE_SETTINGS_FILE);
    return true;
}

bool save(fs::FS &fs, const PersistedSettings &settings) {
    JsonDocument doc;
    writeSettingsObject(doc.to<JsonObject>(), settings, true, true);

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

String buildBackupJson(const String &queueJson, const PersistedSettings &settings,
                       bool includeSettings, bool includeWifi) {
    if (!includeSettings) return queueJson;
    JsonDocument doc;
    if (deserializeJson(doc, queueJson) || !doc.is<JsonObject>()) return queueJson;
    writeSettingsObject(doc["settings"].to<JsonObject>(), settings, false, includeWifi);
    String out;
    serializeJson(doc, out);
    return out;
}

bool applySettingsFromBackupJson(const String &backupJson, PersistedSettings &ioSettings) {
    JsonDocument doc;
    if (deserializeJson(doc, backupJson) || !doc.is<JsonObject>()) return false;
    if (doc["settings"].is<JsonObject>()) {
        return applySettingsObject(doc["settings"].as<JsonObjectConst>(), ioSettings);
    }
    return applySettingsObject(doc.as<JsonObjectConst>(), ioSettings);
}

}  // namespace SettingsFile
