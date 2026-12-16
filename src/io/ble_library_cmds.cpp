#include "ble_manager.h"
#include "power_manager.h"
#include "device_identity.h"
#include "web_server.h"
#include "wifi_portal_probe.h"
#include "../config/app_config.h"
#include "../core/queue_manager.h"
#include "../storage/storage_adapter.h"
#include <ArduinoJson.h>
#include <WiFi.h>
#include <vector>

bool BleManager::processExtendedJsonCommand(const String &cmd, const String &jsonStr) {
    JsonDocument doc;
    if (deserializeJson(doc, jsonStr)) return false;

    if (cmd == "lib_upsert") {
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
        sendAck("lib_upsert", id.length() > 0, id.length() > 0 ? nullptr : "Empty code or save failed");
        return true;
    }

    if (cmd == "lib_delete") {
        sendAck("lib_delete", Queue.deleteLibraryItem(doc["id"] | ""));
        return true;
    }

    if (cmd == "item_count") {
        const String idStr = doc["id"] | "";
        bool ok = false;
        if (idStr.length() > 0 && doc["count"].is<int>()) {
            ok = Queue.setItemCount(idStr, doc["count"].as<int>());
        } else if (doc["delta"].is<int>()) {
            Queue.adjustCurrentCount(doc["delta"].as<int>());
            ok = true;
        }
        if (ok) _needsPreview = true;
        sendAck("item_count", ok);
        return true;
    }

    if (cmd == "counts_reset") {
        bool ok = Queue.resetAllCounts();
        if (ok) _needsPreview = true;
        sendAck("counts_reset", ok);
        return true;
    }

    if (cmd == "pl_upsert") {
        BarcodePlaylist pl;
        pl.id = doc["id"] | "";
        pl.name = doc["name"] | "";
        if (doc["itemIds"].is<JsonArray>()) {
            for (JsonVariant v : doc["itemIds"].as<JsonArray>()) pl.itemIds.push_back(v.as<String>());
        }
        String id = Queue.upsertPlaylist(pl);
        sendAck("pl_upsert", id.length() > 0, id.length() > 0 ? nullptr : "Invalid playlist name");
        return true;
    }

    if (cmd == "pl_delete") {
        sendAck("pl_delete", Queue.deletePlaylist(doc["id"] | ""));
        return true;
    }

    if (cmd == "pl_load") {
        bool ok = Queue.loadPlaylistToQueue(doc["id"] | "", doc["append"] | false);
        if (ok) _needsPreview = true;
        sendAck("pl_load", ok);
        return true;
    }

    if (cmd == "queue_add") {
        sendAck("queue_add", Queue.addToQueueById(doc["id"] | ""));
        return true;
    }

    if (cmd == "queue_clear") {
        bool ok = Queue.clearQueue();
        if (ok) _needsPreview = true;
        sendAck("queue_clear", ok);
        return true;
    }

    if (cmd == "wifi_portal_get") {
        sendPortalStatusResponse("wifi_portal_get", true, PortalProbe.getStatus().summary);
        return true;
    }
    if (cmd == "wifi_portal_check") {
        if (WiFi.status() == WL_CONNECTED) {
            const CaptivePortalStatus cp = PortalProbe.probe();
            sendPortalStatusResponse("wifi_portal_check", true, cp.summary);
        } else {
            sendPortalStatusResponse("wifi_portal_check", false, "Wi-Fi LAN not connected");
        }
        return true;
    }
    if (cmd == "wifi_scan") {
        const bool wasRunning = WebManager.isRunning();
        if (!wasRunning) {
            WiFi.mode(WIFI_STA);
            WiFi.disconnect(true);
            delay(40);
        } else if (!WebManager.isStaMode()) {
            WiFi.mode(WIFI_AP_STA);
        }
        const int n = WiFi.scanNetworks(false, false);
        struct ApEntry { String ssid; int rssi; bool secured; };
        std::vector<ApEntry> list;
        for (int i = 0; i < n; i++) {
            String s = WiFi.SSID(i);
            s.trim();
            if (s.length() == 0) continue;
            const int rssi = WiFi.RSSI(i);
            bool exists = false;
            for (auto &entry : list) {
                if (entry.ssid == s) {
                    if (rssi > entry.rssi) entry.rssi = rssi;
                    exists = true;
                    break;
                }
            }
            if (!exists) list.push_back({s, rssi, WiFi.encryptionType(i) != WIFI_AUTH_OPEN});
        }
        WiFi.scanDelete();
        if (!wasRunning) WiFi.mode(WIFI_OFF);

        for (size_t i = 0; i < list.size(); i++) {
            for (size_t j = i + 1; j < list.size(); j++) {
                if (list[j].rssi > list[i].rssi) {
                    ApEntry tmp = list[i];
                    list[i] = list[j];
                    list[j] = tmp;
                }
            }
        }
        JsonDocument resp;
        resp["cmd"] = "wifi_scan";
        resp["success"] = true;
        JsonArray arr = resp["networks"].to<JsonArray>();
        const size_t limit = min(list.size(), static_cast<size_t>(WIFI_SCAN_MAX_RESULTS));
        for (size_t i = 0; i < limit; i++) {
            JsonObject obj = arr.add<JsonObject>();
            obj["ssid"] = list[i].ssid;
            obj["rssi"] = list[i].rssi;
            obj["secured"] = list[i].secured;
        }
        String out;
        serializeJson(resp, out);
        sendResponse(out);
        return true;
    }
    if (cmd == "wifi_portal_accept") {
        String resMsg;
        bool ok = PortalProbe.tryAutoAccept(resMsg);
        sendPortalStatusResponse("wifi_portal_accept", ok, resMsg);
        return true;
    }
    if (cmd == "wifi_portal_submit") {
        String resMsg;
        bool ok = PortalProbe.submitCustom(doc["url"] | "", doc["method"] | "POST", doc["body"] | "", resMsg);
        sendPortalStatusResponse("wifi_portal_submit", ok, resMsg);
        return true;
    }

    if (cmd == "settings_get") {
        sendSettingsResponse();
        return true;
    }

    if (cmd == "settings_set") {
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
        sendSettingsResponse();
        return true;
    }
    return false;
}

void BleManager::sendPortalStatusResponse(const char *cmdName, bool ok, const String &msg) {
    const CaptivePortalStatus &cp = PortalProbe.getStatus();
    JsonDocument doc;
    doc["cmd"] = cmdName;
    doc["success"] = ok;
    doc["message"] = msg;
    doc["checked"] = cp.checked;
    doc["detected"] = cp.detected;
    doc["httpCode"] = cp.httpCode;
    doc["portalUrl"] = cp.portalUrl;
    doc["formAction"] = cp.formAction;
    doc["formMethod"] = cp.formMethod;
    doc["formFields"] = cp.formFields;
    doc["summary"] = cp.summary;
    String out;
    serializeJson(doc, out);
    sendResponse(out);
}

void BleManager::sendSettingsResponse() {
    PowerStatus ps = Power.readPowerStatus();
    JsonDocument doc;
    doc["cmd"] = "settings_get";
    doc["success"] = true;
    doc["fwVersion"] = APP_VERSION;
    doc["sleepEnabled"] = Storage.loadSleepEnabled();
    doc["autoDimEnabled"] = Storage.loadAutoDimEnabled();
    doc["s3Wake"] = Storage.loadS3WakeEnabled();
    doc["frontlight"] = Power.getFrontlight();
    doc["lightSlot"] = Power.getActiveLightSlot();
    JsonArray lpArr = doc["lightPresets"].to<JsonArray>();
    for (size_t i = 0; i < LIGHT_PRESET_COUNT; i++) lpArr.add(Power.getLightPreset(i));
    doc["deviceName"] = DeviceIdentity::getBleDeviceName();
    doc["mac"] = DeviceIdentity::getBleMac();
    doc["battery"] = Power.formatBatteryText(ps);
    doc["charging"] = (ps.chargeState == CHARGE_CHARGING);
    doc["chargeState"] = static_cast<int>(ps.chargeState);
    String out;
    serializeJson(doc, out);
    sendResponse(out);
}
