#include "web_server.h"
#include "power_manager.h"
#include "device_identity.h"
#include "../config/app_config.h"
#include "../core/queue_manager.h"
#include "../storage/storage_adapter.h"
#include <ArduinoJson.h>

void BarcodeWebServer::registerLibraryHandlers() {
    _server.on("/api/library/upsert", HTTP_POST, std::bind(&BarcodeWebServer::handleLibraryUpsert, this));
    _server.on("/api/library/delete", HTTP_POST, std::bind(&BarcodeWebServer::handleLibraryDelete, this));
    _server.on("/api/item/count", HTTP_POST, std::bind(&BarcodeWebServer::handleItemCount, this));
    _server.on("/api/counts/reset", HTTP_POST, std::bind(&BarcodeWebServer::handleCountsReset, this));
    _server.on("/api/playlists/upsert", HTTP_POST, std::bind(&BarcodeWebServer::handlePlaylistUpsert, this));
    _server.on("/api/playlists/delete", HTTP_POST, std::bind(&BarcodeWebServer::handlePlaylistDelete, this));
    _server.on("/api/playlists/load", HTTP_POST, std::bind(&BarcodeWebServer::handlePlaylistLoad, this));
    _server.on("/api/queue/add", HTTP_POST, std::bind(&BarcodeWebServer::handleQueueAdd, this));
    _server.on("/api/queue/clear", HTTP_POST, std::bind(&BarcodeWebServer::handleQueueClear, this));
    _server.on("/api/settings", HTTP_GET, std::bind(&BarcodeWebServer::handleSettingsGet, this));
    _server.on("/api/settings", HTTP_POST, std::bind(&BarcodeWebServer::handleSettingsSet, this));
}

void BarcodeWebServer::handleLibraryUpsert() {
    touchClientActivity();
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    const String idStr = doc["id"] | "";
    const BarcodeItem *existing = (idStr.length() > 0) ? Queue.findLibraryItem(idStr) : nullptr;
    const int32_t defaultCnt = existing ? existing->count : 0;
    BarcodeItem item = {
        idStr,
        doc["title"] | "Barcode",
        doc["code"] | "",
        doc["type"] | "auto",
        doc["notes"] | "",
        doc["count"].is<int>() ? max<int32_t>(0, doc["count"].as<int>()) : defaultCnt,
        true
    };
    const bool addToQueue = doc["addToQueue"] | false;
    String id = Queue.upsertLibraryItem(item, addToQueue);
    if (id.length() == 0) {
        _server.send(400, "application/json", "{\"error\":\"Empty code or save failed\"}");
        return;
    }
    JsonDocument resp;
    resp["success"] = true;
    resp["id"] = id;
    String out;
    serializeJson(resp, out);
    _server.send(200, "application/json", out);
}

void BarcodeWebServer::handleLibraryDelete() {
    touchClientActivity();
    String id = _server.arg("id");
    if (id.length() == 0 && _server.hasArg("plain")) {
        JsonDocument doc;
        if (!deserializeJson(doc, _server.arg("plain"))) id = doc["id"] | "";
    }
    if (Queue.deleteLibraryItem(id)) {
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(400, "application/json", "{\"error\":\"Item not found\"}");
    }
}

void BarcodeWebServer::handleItemCount() {
    touchClientActivity();
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }
    const String id = doc["id"] | "";
    bool ok = false;
    if (id.length() > 0 && doc["count"].is<int>()) {
        ok = Queue.setItemCount(id, doc["count"].as<int>());
    } else if (doc["delta"].is<int>()) {
        Queue.adjustCurrentCount(doc["delta"].as<int>());
        ok = true;
    }
    if (ok) {
        _needsPreview = true;
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(400, "application/json", "{\"error\":\"Update count failed\"}");
    }
}

void BarcodeWebServer::handleCountsReset() {
    touchClientActivity();
    if (Queue.resetAllCounts()) {
        _needsPreview = true;
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(500, "application/json", "{\"error\":\"Reset counts failed\"}");
    }
}

void BarcodeWebServer::handlePlaylistUpsert() {
    touchClientActivity();
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    BarcodePlaylist pl;
    pl.id = doc["id"] | "";
    pl.name = doc["name"] | "";
    if (doc["itemIds"].is<JsonArray>()) {
        for (JsonVariant v : doc["itemIds"].as<JsonArray>()) pl.itemIds.push_back(v.as<String>());
    }
    String id = Queue.upsertPlaylist(pl);
    if (id.length() == 0) {
        _server.send(400, "application/json", "{\"error\":\"Invalid playlist name\"}");
        return;
    }
    JsonDocument resp;
    resp["success"] = true;
    resp["id"] = id;
    String out;
    serializeJson(resp, out);
    _server.send(200, "application/json", out);
}

void BarcodeWebServer::handlePlaylistDelete() {
    touchClientActivity();
    String id = _server.arg("id");
    if (id.length() == 0 && _server.hasArg("plain")) {
        JsonDocument doc;
        if (!deserializeJson(doc, _server.arg("plain"))) id = doc["id"] | "";
    }
    if (Queue.deletePlaylist(id)) _server.send(200, "application/json", "{\"success\":true}");
    else _server.send(400, "application/json", "{\"error\":\"Playlist not found\"}");
}

void BarcodeWebServer::handlePlaylistLoad() {
    touchClientActivity();
    String id = _server.arg("id");
    bool append = (_server.arg("append") == "1" || _server.arg("append") == "true");
    if (id.length() == 0 && _server.hasArg("plain")) {
        JsonDocument doc;
        if (!deserializeJson(doc, _server.arg("plain"))) {
            id = doc["id"] | "";
            append = doc["append"] | false;
        }
    }
    if (Queue.loadPlaylistToQueue(id, append)) {
        _needsPreview = true;
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(400, "application/json", "{\"error\":\"Playlist load failed\"}");
    }
}

void BarcodeWebServer::handleQueueAdd() {
    touchClientActivity();
    String id = _server.arg("id");
    if (id.length() == 0 && _server.hasArg("plain")) {
        JsonDocument doc;
        if (!deserializeJson(doc, _server.arg("plain"))) id = doc["id"] | "";
    }
    if (Queue.addToQueueById(id)) _server.send(200, "application/json", "{\"success\":true}");
    else _server.send(400, "application/json", "{\"error\":\"Item not found\"}");
}

void BarcodeWebServer::handleQueueClear() {
    touchClientActivity();
    if (Queue.clearQueue()) {
        _needsPreview = true;
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(500, "application/json", "{\"error\":\"Failed to clear queue\"}");
    }
}

void BarcodeWebServer::handleSettingsGet() {
    touchClientActivity();
    PowerStatus ps = Power.readPowerStatus();
    JsonDocument doc;
    doc["fwVersion"] = APP_VERSION;
    doc["sleepEnabled"] = Storage.loadSleepEnabled();
    doc["autoDimEnabled"] = Storage.loadAutoDimEnabled();
    doc["s3Wake"] = Storage.loadS3WakeEnabled();
    doc["frontlight"] = Power.getFrontlight();
    doc["lightSlot"] = Power.getActiveLightSlot();
    JsonArray lpArr = doc["lightPresets"].to<JsonArray>();
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) lpArr.add(Power.getLightPreset(i));
    doc["deviceName"] = _isStaMode ? String(WIFI_MDNS_HOST) + ".local" : DeviceIdentity::getSoftApSsid();
    doc["mac"] = _isStaMode ? DeviceIdentity::getWifiStaMac() : DeviceIdentity::getWifiApMac();
    doc["battery"] = Power.formatBatteryText(ps);
    doc["charging"] = (ps.chargeState == CHARGE_CHARGING);
    doc["chargeState"] = static_cast<int>(ps.chargeState);

    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void BarcodeWebServer::handleSettingsSet() {
    touchClientActivity();
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, _server.arg("plain"))) {
        _server.send(400, "application/json", "{\"error\":\"Invalid JSON\"}");
        return;
    }

    if (doc["sleepEnabled"].is<bool>()) Storage.saveSleepEnabled(doc["sleepEnabled"].as<bool>());
    if (doc["autoDimEnabled"].is<bool>()) Storage.saveAutoDimEnabled(doc["autoDimEnabled"].as<bool>());
    if (doc["s3Wake"].is<bool>()) Storage.saveS3WakeEnabled(doc["s3Wake"].as<bool>());
    if (doc["lightPresets"].is<JsonArray>() && doc["lightPresets"].as<JsonArray>().size() >= LIGHT_PRESET_COUNT) {
        uint8_t presets[LIGHT_PRESET_COUNT];
        JsonArray arr = doc["lightPresets"].as<JsonArray>();
        for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) {
            presets[i] = static_cast<uint8_t>(constrain(arr[i] | DEFAULT_LIGHT_PRESET_1, FRONTLIGHT_STEP_PCT, 100));
        }
        Power.setLightPresets(presets);
        Storage.saveLightPresets(presets);
        if (Power.getActiveLightSlot() >= 1) {
            Power.selectLightSlot(Power.getActiveLightSlot());
            Storage.saveFrontlight(Power.getFrontlight());
        }
    }
    if (doc["lightSlot"].is<int>()) {
        const uint8_t slot = static_cast<uint8_t>(constrain(doc["lightSlot"].as<int>(), 0, LIGHT_PRESET_COUNT));
        Power.selectLightSlot(slot);
        Storage.saveLightSlot(slot);
        Storage.saveFrontlight(Power.getFrontlight());
    } else if (doc["frontlight"].is<int>()) {
        const uint8_t lvl = static_cast<uint8_t>(constrain(doc["frontlight"].as<int>(), 0, 255));
        Power.setFrontlight(lvl);
        Storage.saveLightSlot(Power.getActiveLightSlot());
        Storage.saveFrontlight(Power.getFrontlight());
    }
    _needsSettingsRefresh = true;
    handleSettingsGet();
}
