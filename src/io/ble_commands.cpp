#include "ble_manager.h"
#include "power_manager.h"
#include "device_identity.h"
#include "wifi_portal_probe.h"
#include "../config/app_config.h"
#include "../core/queue_manager.h"
#include "../storage/storage_adapter.h"
#include <ArduinoJson.h>

String BleManager::executeExternalJson(const String &jsonStr) {
    String out;
    _captureOut = &out;
    processJsonCommand(jsonStr);
    _captureOut = nullptr;
    return out;
}

void BleManager::processCommand(const String &raw) {
    String cmd = raw;
    cmd.trim();
    if (cmd.length() == 0) return;

    if (cmd.startsWith("{")) {
        processJsonCommand(cmd);
        return;
    }

    String lower = cmd;
    lower.toLowerCase();
    if (lower == "list" || lower == "queue") {
        sendQueueResponse(true);
    } else if (lower == "next") {
        Queue.next();
        _needsPreview = true;
        sendAck("next", true);
    } else if (lower == "prev") {
        Queue.prev();
        _needsPreview = true;
        sendAck("prev", true);
    } else if (lower == "exit" || lower == "save") {
        Queue.save();
        _shouldExitBle = true;
        sendAck("save", true);
    } else if (lower == "reboot") {
        sendAck("reboot", true);
        delay(400);
        Power.rebootToLauncher();
    } else {
        sendAck("unknown", false, "Send JSON or list/next/prev/save/reboot");
    }
}

void BleManager::processJsonCommand(const String &jsonStr) {
    JsonDocument doc;
    if (deserializeJson(doc, jsonStr)) {
        sendAck("parse", false, "Invalid JSON");
        return;
    }

    const String cmd = doc["cmd"] | "";
    if (cmd == "queue") {
        sendQueueResponse(true);
    } else if (cmd == "state") {
        sendQueueResponse(false);
    } else if (cmd == "add") {
        const int editIdx = doc["index"] | -1;
        BarcodeItem item = {
            doc["id"] | "",
            doc["title"] | "Barcode",
            doc["code"] | "",
            doc["type"] | "auto",
            doc["notes"] | "",
            max<int32_t>(0, doc["count"] | 0),
            true
        };
        if (item.code.length() == 0) {
            sendAck("add", false, "Empty code");
            return;
        }
        bool ok = (editIdx >= 0 && static_cast<size_t>(editIdx) < Queue.count())
                      ? Queue.update(static_cast<size_t>(editIdx), item)
                      : Queue.add(item);
        sendAck("add", ok);
    } else if (cmd == "delete") {
        const int idx = doc["index"] | -1;
        bool ok = (idx >= 0 && static_cast<size_t>(idx) < Queue.count()) && Queue.remove(static_cast<size_t>(idx));
        sendAck("delete", ok);
    } else if (cmd == "reorder") {
        const int from = doc["from"] | -1;
        const int to = doc["to"] | -1;
        bool ok = (from >= 0 && to >= 0) && Queue.move(static_cast<size_t>(from), static_cast<size_t>(to));
        sendAck("reorder", ok);
    } else if (cmd == "select") {
        Queue.setActiveIndex(doc["index"] | 0);
        _needsPreview = true;
        sendAck("select", true);
    } else if (cmd == "import") {
        String rawImport;
        if (doc["data"].is<JsonObject>() || doc["data"].is<JsonArray>()) {
            serializeJson(doc["data"], rawImport);
        } else {
            serializeJson(doc["items"], rawImport);
        }
        const bool merge = doc["merge"] | false;
        const bool importSettings = doc["importSettings"] | false;
        const bool ok = Queue.importJson(rawImport, merge);
        if (ok) {
            _needsPreview = true;
            if (importSettings && Storage.importSettingsFromBackupJson(rawImport)) {
                _needsSettingsRefresh = true;
            }
        }
        sendAck("import", ok, ok ? nullptr : "Import failed");
    } else if (cmd == "wifi_get") {
        sendWifiStatusResponse();
    } else if (cmd == "wifi_set") {
        const bool clear = doc["clear"] | false;
        String removeSsid = doc["removeSsid"] | "";
        String ssid = doc["ssid"] | "";
        String pass = doc["pass"] | "";
        removeSsid.trim();
        ssid.trim();
        if (clear) Storage.clearWifiCredentials();
        else if (removeSsid.length() > 0) Storage.removeWifiNetwork(removeSsid);
        else if (ssid.length() == 0) Storage.clearWifiCredentials();
        else Storage.saveWifiNetwork(ssid, pass);
        sendAck("wifi_set", true);
    } else if (cmd == "save") {
        Queue.save();
        _shouldExitBle = true;
        sendAck("save", true);
    } else if (cmd == "restart") {
        sendAck("restart", true);
        delay(400);
        Power.rebootToLauncher();
    } else if (!processExtendedJsonCommand(cmd, jsonStr)) {
        sendAck(cmd.c_str(), false, "Unsupported cmd");
    }
}

void BleManager::sendQueueResponse(bool includeItems) {
    JsonDocument doc;
    doc["cmd"] = includeItems ? "queue" : "state";
    doc["version"] = QUEUE_SCHEMA_VERSION;
    doc["fwVersion"] = APP_VERSION;

    if (includeItems) {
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
        for (const auto &id : pl.itemIds) ids.add(id);
    }

    JsonArray qIdsArr = doc["queue"].to<JsonArray>();
    for (const auto &id : Queue.getQueueIds()) qIdsArr.add(id);

    doc["activePlaylistId"] = Queue.getActivePlaylistId();
    doc["activeIndex"] = Queue.getActiveIndex();
    doc["storage"] = Storage.storageLabel();
    doc["deviceName"] = DeviceIdentity::getBleDeviceName();
    doc["mac"] = DeviceIdentity::getBleMac();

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
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) lpArr.add(Power.getLightPreset(i));

    const CaptivePortalStatus &cp = PortalProbe.getStatus();
    doc["portalDetected"] = cp.detected;
    if (cp.detected) doc["portalUrl"] = cp.portalUrl;

    String out;
    serializeJson(doc, out);
    sendResponse(out);
}

void BleManager::sendWifiStatusResponse() {
    const std::vector<SavedWifiNetwork> saved = Storage.loadSavedWifiNetworks();
    const CaptivePortalStatus &cp = PortalProbe.getStatus();
    JsonDocument doc;
    doc["cmd"] = "wifi_get";
    doc["savedSsid"] = saved.empty() ? "" : saved[0].ssid;
    JsonArray netArr = doc["savedNetworks"].to<JsonArray>();
    for (const auto &net : saved) {
        JsonObject o = netArr.add<JsonObject>();
        o["ssid"] = net.ssid;
        o["hasPass"] = net.pass.length() > 0;
    }
    doc["mdns"] = String(WIFI_MDNS_HOST) + ".local";
    doc["mac"] = DeviceIdentity::getWifiStaMac();
    doc["apSsid"] = DeviceIdentity::getSoftApSsid();
    doc["apPass"] = WIFI_AP_PASS;
    doc["portalDetected"] = cp.detected;
    doc["portalUrl"] = cp.portalUrl;
    doc["portalSummary"] = cp.summary;
    String out;
    serializeJson(doc, out);
    sendResponse(out);
}

void BleManager::sendAck(const char *cmd, bool ok, const char *msg) {
    JsonDocument doc;
    doc["cmd"] = cmd;
    doc["success"] = ok;
    if (msg) doc["error"] = msg;
    String out;
    serializeJson(doc, out);
    sendResponse(out);
}
