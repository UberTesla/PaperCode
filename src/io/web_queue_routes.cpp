#include "web_server.h"
#include "power_manager.h"
#include "device_identity.h"
#include "wifi_portal_probe.h"
#include "../config/app_config.h"
#include "../core/queue_manager.h"
#include "../storage/storage_adapter.h"
#include <ArduinoJson.h>

void BarcodeWebServer::handleQueue() {
    touchClientActivity();
    JsonDocument doc;
    doc["version"] = QUEUE_SCHEMA_VERSION;
    doc["fwVersion"] = APP_VERSION;

    JsonArray itemsArr = doc["items"].to<JsonArray>();
    for (size_t i = 0; i < Queue.count(); i++) {
        BarcodeItem item = Queue.getItem(i);
        JsonObject obj = itemsArr.add<JsonObject>();
        obj["id"] = item.id;
        obj["title"] = item.title;
        obj["code"] = item.code;
        obj["type"] = item.type;
        obj["notes"] = item.notes;
        if (item.count > 0) obj["count"] = item.count;
        if (!item.inLibrary) obj["inLibrary"] = false;
    }

    JsonArray libArr = doc["library"].to<JsonArray>();
    for (const auto &item : Queue.getLibrary()) {
        JsonObject obj = libArr.add<JsonObject>();
        obj["id"] = item.id;
        obj["title"] = item.title;
        obj["code"] = item.code;
        obj["type"] = item.type;
        obj["notes"] = item.notes;
        if (item.count > 0) obj["count"] = item.count;
        if (!item.inLibrary) obj["inLibrary"] = false;
    }

    JsonArray plArr = doc["playlists"].to<JsonArray>();
    for (const auto &pl : Queue.getPlaylists()) {
        JsonObject obj = plArr.add<JsonObject>();
        obj["id"] = pl.id;
        obj["name"] = pl.name;
        JsonArray ids = obj["itemIds"].to<JsonArray>();
        for (const auto &id : pl.itemIds) {
            ids.add(id);
        }
    }

    JsonArray qIdsArr = doc["queue"].to<JsonArray>();
    for (const auto &id : Queue.getQueueIds()) {
        qIdsArr.add(id);
    }

    doc["activePlaylistId"] = Queue.getActivePlaylistId();
    doc["activeIndex"] = Queue.getActiveIndex();
    doc["storage"] = Storage.storageLabel();
    doc["wifiMode"] = _isStaMode ? "sta" : "ap";
    doc["deviceName"] = _isStaMode ? String(WIFI_MDNS_HOST) + ".local" : DeviceIdentity::getSoftApSsid();
    doc["mac"] = _isStaMode ? DeviceIdentity::getWifiStaMac() : DeviceIdentity::getWifiApMac();

    PowerStatus ps = Power.readPowerStatus();
    doc["battery"] = Power.formatBatteryText(ps);
    doc["charging"] = (ps.chargeState == CHARGE_CHARGING);
    doc["chargeState"] = static_cast<int>(ps.chargeState);
    doc["sleepEnabled"] = Storage.loadSleepEnabled();
    doc["autoDimEnabled"] = Storage.loadAutoDimEnabled();
    doc["s3Wake"] = Storage.loadS3WakeEnabled();
    doc["frontlight"] = Power.getFrontlight();
    doc["lightSlot"] = Power.getActiveLightSlot();
    JsonArray lpArr = doc["lightPresets"].to<JsonArray>();
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) {
        lpArr.add(Power.getLightPreset(i));
    }
    const auto savedNets = Storage.loadSavedWifiNetworks();
    doc["hasSavedWifi"] = !savedNets.empty();
    doc["savedSsid"] = savedNets.empty() ? "" : savedNets[0].ssid;
    doc["apSsid"] = DeviceIdentity::getSoftApSsid();
    doc["apPass"] = WIFI_AP_PASS;
    const CaptivePortalStatus &cp = PortalProbe.getStatus();
    doc["portalDetected"] = cp.detected;
    doc["portalBridgeAp"] = _portalBridgeAp;
    if (_portalBridgeAp) doc["apIp"] = WIFI_PORTAL_IP;
    if (cp.detected) doc["portalUrl"] = cp.portalUrl;

    String response;
    serializeJson(doc, response);
    _server.send(200, "application/json", response);
}

void BarcodeWebServer::handleAdd() {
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

    int editIdx = doc["index"] | -1;
    BarcodeItem item;
    item.id = doc["id"] | "";
    item.title = doc["title"] | "Barcode";
    item.code = doc["code"] | "";
    item.type = doc["type"] | "auto";
    item.notes = doc["notes"] | "";

    if (item.code.length() == 0) {
        _server.send(400, "application/json", "{\"error\":\"Empty code\"}");
        return;
    }

    if (editIdx >= 0 && static_cast<size_t>(editIdx) < Queue.count()) {
        Queue.update(static_cast<size_t>(editIdx), item);
    } else {
        Queue.add(item);
    }
    _server.send(200, "application/json", "{\"success\":true}");
}

void BarcodeWebServer::handleDelete() {
    touchClientActivity();
    if (!_server.hasArg("index")) {
        _server.send(400, "application/json", "{\"error\":\"Missing index\"}");
        return;
    }
    int idx = _server.arg("index").toInt();
    if (idx >= 0 && static_cast<size_t>(idx) < Queue.count()) {
        Queue.remove(static_cast<size_t>(idx));
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(400, "application/json", "{\"error\":\"Out of range\"}");
    }
}

void BarcodeWebServer::handleReorder() {
    touchClientActivity();
    if (!_server.hasArg("from") || !_server.hasArg("to")) {
        _server.send(400, "application/json", "{\"error\":\"Missing params\"}");
        return;
    }
    int from = _server.arg("from").toInt();
    int to = _server.arg("to").toInt();
    if (Queue.move(static_cast<size_t>(from), static_cast<size_t>(to))) {
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(400, "application/json", "{\"error\":\"Reorder failed\"}");
    }
}

void BarcodeWebServer::handleSelect() {
    touchClientActivity();
    if (!_server.hasArg("index")) {
        _server.send(400, "application/json", "{\"error\":\"Missing index\"}");
        return;
    }
    Queue.setActiveIndex(_server.arg("index").toInt());
    _needsPreview = true;
    _server.send(200, "application/json", "{\"success\":true}");
}

void BarcodeWebServer::handleSave() {
    touchClientActivity();
    Queue.save();
    _shouldExitWifi = true;
    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Saving and exiting Wi-Fi mode\"}");
}

void BarcodeWebServer::handleExport() {
    touchClientActivity();
    const bool includeSettings = (_server.arg("settings") == "1" || _server.arg("settings") == "true");
    _server.sendHeader("Content-Disposition", "attachment; filename=\"papercode-backup.json\"");
    _server.send(200, "application/json", Storage.exportBackupJson(Queue.exportJson(), includeSettings, false));
}

void BarcodeWebServer::handleImport() {
    touchClientActivity();
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
        return;
    }
    bool merge = (_server.arg("merge") == "1" || _server.arg("merge") == "true");
    bool importSettings = (_server.arg("settings") == "1" || _server.arg("settings") == "true");
    String payload = _server.arg("plain");

    JsonDocument doc;
    if (!deserializeJson(doc, payload) && doc.is<JsonObject>() &&
        (doc["data"].is<JsonObject>() || doc["data"].is<JsonArray>())) {
        merge = doc["merge"] | merge;
        importSettings = doc["importSettings"] | importSettings;
        payload = "";
        serializeJson(doc["data"], payload);
    }

    if (Queue.importJson(payload, merge)) {
        _needsPreview = true;
        if (importSettings && Storage.importSettingsFromBackupJson(payload)) {
            _needsSettingsRefresh = true;
        }
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(400, "application/json", "{\"error\":\"Import failed\"}");
    }
}

void BarcodeWebServer::handleRestart() {
    touchClientActivity();
    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Rebooting device\"}");
    delay(500);
    Power.rebootToLauncher();
}
