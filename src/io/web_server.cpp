#include "web_server.h"
#include "web_ui.h"
#include "power_manager.h"
#include "../config/app_config.h"
#include "../core/queue_manager.h"
#include <ArduinoJson.h>
#include <ESPmDNS.h>

BarcodeWebServer WebManager;

BarcodeWebServer::BarcodeWebServer()
    : _server(HTTP_PORT),
      _running(false),
      _isStaMode(false),
      _shouldExitWifi(false),
      _needsPreview(false),
      _needsReconnect(false) {}

void BarcodeWebServer::stop() {
    if (!_running) return;

    _server.stop();
    if (_isStaMode) {
        MDNS.end();
        WiFi.disconnect(true);
    } else {
        _dnsServer.stop();
        WiFi.softAPdisconnect(true);
    }
    WiFi.mode(WIFI_OFF);

    _running = false;
    _isStaMode = false;
    _shouldExitWifi = false;
    _needsPreview = false;
    _needsReconnect = false;
    _activeSsid = "";
    _activeIp = "";

    Serial.println("[WIFI] Wi-Fi stopped.");
}

void BarcodeWebServer::handle() {
    if (!_running) return;
    if (!_isStaMode) {
        _dnsServer.processNextRequest();
    }
    _server.handleClient();
}

void BarcodeWebServer::registerHandlers() {
    _server.on("/", HTTP_GET, std::bind(&BarcodeWebServer::handleRoot, this));
    _server.on("/api/queue", HTTP_GET, std::bind(&BarcodeWebServer::handleQueue, this));
    _server.on("/api/add", HTTP_POST, std::bind(&BarcodeWebServer::handleAdd, this));
    _server.on("/api/delete", HTTP_POST, std::bind(&BarcodeWebServer::handleDelete, this));
    _server.on("/api/reorder", HTTP_POST, std::bind(&BarcodeWebServer::handleReorder, this));
    _server.on("/api/select", HTTP_POST, std::bind(&BarcodeWebServer::handleSelect, this));
    _server.on("/api/save", HTTP_POST, std::bind(&BarcodeWebServer::handleSave, this));
    _server.on("/api/export", HTTP_GET, std::bind(&BarcodeWebServer::handleExport, this));
    _server.on("/api/import", HTTP_POST, std::bind(&BarcodeWebServer::handleImport, this));
    _server.on("/api/restart", HTTP_POST, std::bind(&BarcodeWebServer::handleRestart, this));

    // Wi-Fi STA configuration endpoints
    _server.on("/api/wifi/status", HTTP_GET, std::bind(&BarcodeWebServer::handleWifiStatus, this));
    _server.on("/api/wifi/scan", HTTP_GET, std::bind(&BarcodeWebServer::handleWifiScan, this));
    _server.on("/api/wifi/config", HTTP_POST, std::bind(&BarcodeWebServer::handleWifiConfig, this));

    // Captive Portal Detection redirects (SoftAP mode)
    _server.on("/generate_204", std::bind(&BarcodeWebServer::handleCaptivePortal, this));
    _server.on("/hotspot-detect.html", std::bind(&BarcodeWebServer::handleCaptivePortal, this));
    _server.on("/canonical.html", std::bind(&BarcodeWebServer::handleCaptivePortal, this));
    _server.on("/connecttest.txt", std::bind(&BarcodeWebServer::handleCaptivePortal, this));

    _server.onNotFound([this]() {
        if (_isStaMode) {
            _server.send(404, "text/plain", "Not Found");
        } else {
            handleCaptivePortal();
        }
    });
}

void BarcodeWebServer::handleCaptivePortal() {
    _server.sendHeader("Location", String("http://") + WIFI_PORTAL_IP + "/", true);
    _server.send(302, "text/plain", "");
}

void BarcodeWebServer::handleRoot() {
    _server.send_P(200, "text/html", INDEX_HTML);
}

void BarcodeWebServer::handleQueue() {
    JsonDocument doc;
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
    doc["wifiMode"] = _isStaMode ? "sta" : "ap";

    float v = 0.0f;
    int pct = 0;
    char bStr[32];
    if (Power.readBattery(v, pct)) {
        snprintf(bStr, sizeof(bStr), "%.2fV (%d%%)", v, pct);
    } else {
        snprintf(bStr, sizeof(bStr), "USB Power");
    }
    doc["battery"] = bStr;

    String response;
    serializeJson(doc, response);
    _server.send(200, "application/json", response);
}

void BarcodeWebServer::handleAdd() {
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
    item.id = String(millis());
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
    if (!_server.hasArg("index")) {
        _server.send(400, "application/json", "{\"error\":\"Missing index\"}");
        return;
    }
    Queue.setActiveIndex(_server.arg("index").toInt());
    _needsPreview = true;
    _server.send(200, "application/json", "{\"success\":true}");
}

void BarcodeWebServer::handleSave() {
    Queue.save();
    _shouldExitWifi = true;
    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Saving and exiting Wi-Fi mode\"}");
}

void BarcodeWebServer::handleExport() {
    _server.sendHeader("Content-Disposition", "attachment; filename=\"barcodes.json\"");
    _server.send(200, "application/json", Queue.exportJson());
}

void BarcodeWebServer::handleImport() {
    if (!_server.hasArg("plain")) {
        _server.send(400, "application/json", "{\"error\":\"Missing body\"}");
        return;
    }
    if (Queue.importJson(_server.arg("plain"))) {
        _server.send(200, "application/json", "{\"success\":true}");
    } else {
        _server.send(400, "application/json", "{\"error\":\"Import failed\"}");
    }
}

void BarcodeWebServer::handleRestart() {
    _server.send(200, "application/json", "{\"success\":true,\"message\":\"Rebooting device\"}");
    delay(500);
    ESP.restart();
}
