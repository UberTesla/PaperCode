#include "ble_manager.h"
#include "power_manager.h"
#include "../config/app_config.h"
#include "../core/queue_manager.h"
#include "../storage/storage_adapter.h"
#include <ArduinoJson.h>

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
        sendQueueResponse();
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
        ESP.restart();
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
        sendQueueResponse();
    } else if (cmd == "add") {
        const int editIdx = doc["index"] | -1;
        BarcodeItem item = {
            String(millis()),
            doc["title"] | "Barcode",
            doc["code"] | "",
            doc["type"] | "auto",
            doc["notes"] | ""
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
        String itemsJson;
        serializeJson(doc["items"], itemsJson);
        sendAck("import", Queue.importJson(itemsJson));
    } else if (cmd == "wifi_get") {
        sendWifiStatusResponse();
    } else if (cmd == "wifi_set") {
        String ssid = doc["ssid"] | "";
        String pass = doc["pass"] | "";
        ssid.trim();
        if (ssid.length() == 0) Storage.clearWifiCredentials();
        else Storage.saveWifiCredentials(ssid, pass);
        sendAck("wifi_set", true);
    } else if (cmd == "save") {
        Queue.save();
        _shouldExitBle = true;
        sendAck("save", true);
    } else if (cmd == "restart") {
        sendAck("restart", true);
        delay(400);
        ESP.restart();
    } else {
        sendAck(cmd.c_str(), false, "Unsupported cmd");
    }
}

void BleManager::sendQueueResponse() {
    JsonDocument doc;
    doc["cmd"] = "queue";
    JsonArray itemsArr = doc["items"].to<JsonArray>();
    for (size_t i = 0; i < Queue.count(); i++) {
        BarcodeItem item = Queue.getItem(i);
        JsonObject obj = itemsArr.add<JsonObject>();
        obj["id"] = item.id;
        obj["title"] = item.title;
        obj["code"] = item.code;
        obj["type"] = item.type;
        obj["notes"] = item.notes;
    }
    doc["activeIndex"] = Queue.getActiveIndex();
    doc["storage"] = Queue.isSDCard() ? "SD" : "Flash";

    float v = 0.0f;
    int pct = 0;
    char bStr[32];
    if (Power.readBattery(v, pct)) snprintf(bStr, sizeof(bStr), "%.2fV (%d%%)", v, pct);
    else snprintf(bStr, sizeof(bStr), "USB Power");
    doc["battery"] = bStr;

    String out;
    serializeJson(doc, out);
    sendResponse(out);
}

void BleManager::sendWifiStatusResponse() {
    String ssid, pass;
    const bool hasSaved = Storage.loadWifiCredentials(ssid, pass);
    JsonDocument doc;
    doc["cmd"] = "wifi_get";
    doc["savedSsid"] = hasSaved ? ssid : "";
    doc["mdns"] = String(WIFI_MDNS_HOST) + ".local";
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
