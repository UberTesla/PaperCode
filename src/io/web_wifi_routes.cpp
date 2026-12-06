#include "web_server.h"
#include "device_identity.h"
#include "wifi_portal_probe.h"
#include "../config/app_config.h"
#include "../storage/storage_adapter.h"
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <vector>

void BarcodeWebServer::start() {
    startStaOrFallback();
}

void BarcodeWebServer::startSoftApOnly() {
    if (_running) stop();
    _shouldExitWifi = false;
    _needsPreview = false;
    _needsReconnect = false;
    _needsSettingsRefresh = false;
    _lastClientMs = 0;
    PortalProbe.reset();

    startSoftAp();
    registerHandlers();
    _server.begin();
    _running = true;
}

bool BarcodeWebServer::startStaOrFallback() {
    if (_running) stop();
    _shouldExitWifi = false;
    _needsPreview = false;
    _needsReconnect = false;
    _needsSettingsRefresh = false;
    _lastClientMs = 0;
    PortalProbe.reset();

    String ssid, pass;
    bool connectedSta = false;
    if (Storage.loadWifiCredentials(ssid, pass) && startSta(ssid, pass)) {
        connectedSta = true;
    } else {
        startSoftAp();
    }
    registerHandlers();
    _server.begin();
    _running = true;
    return connectedSta;
}

bool BarcodeWebServer::startSta(const String &ssid, const String &pass) {
    Serial.printf("[WIFI] Connecting to saved Wi-Fi '%s'...\n", ssid.c_str());
    WiFi.mode(WIFI_STA);
    WiFi.setHostname(WIFI_MDNS_HOST);
    WiFi.begin(ssid.c_str(), pass.c_str());

    const uint32_t startMs = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - startMs) < WIFI_STA_TIMEOUT_MS) {
        delay(200);
    }

    if (WiFi.status() != WL_CONNECTED) {
        Serial.println("[WIFI] STA connection timed out. Falling back to SoftAP...");
        WiFi.disconnect(true);
        return false;
    }

    _isStaMode = true;
    _activeSsid = ssid;
    _activeIp = WiFi.localIP().toString();

    if (MDNS.begin(WIFI_MDNS_HOST)) {
        MDNS.addService("http", "tcp", HTTP_PORT);
        Serial.printf("[WIFI] mDNS started: http://%s.local\n", WIFI_MDNS_HOST);
    }

    Serial.printf("[WIFI] STA connected! IP: %s (MAC %s)\n",
                  _activeIp.c_str(), DeviceIdentity::getWifiStaMac().c_str());
    PortalProbe.probe();
    return true;
}

void BarcodeWebServer::startSoftAp() {
    const String apSsid = DeviceIdentity::getSoftApSsid();
    Serial.printf("[WIFI] Starting offline SoftAP mode '%s'...\n", apSsid.c_str());
    WiFi.mode(WIFI_AP);
    IPAddress apIP;
    IPAddress netMsk;
    apIP.fromString(WIFI_PORTAL_IP);
    netMsk.fromString(WIFI_AP_SUBNET_MASK);
    WiFi.softAPConfig(apIP, apIP, netMsk);
    WiFi.softAP(apSsid.c_str(), WIFI_AP_PASS, WIFI_AP_CHANNEL);

    _dnsServer.start(DNS_PORT, "*", apIP);
    _isStaMode = false;
    _activeSsid = apSsid;
    _activeIp = WiFi.softAPIP().toString();

    Serial.printf("[WIFI] AP started: %s (IP: %s, MAC: %s)\n",
                  _activeSsid.c_str(), _activeIp.c_str(), DeviceIdentity::getWifiApMac().c_str());
}

void BarcodeWebServer::handleWifiStatus() {
    touchClientActivity();
    String savedSsid, savedPass;
    const bool hasSaved = Storage.loadWifiCredentials(savedSsid, savedPass);
    const CaptivePortalStatus &cp = PortalProbe.getStatus();

    JsonDocument doc;
    doc["mode"] = _isStaMode ? "sta" : "ap";
    doc["ssid"] = _activeSsid;
    doc["apSsid"] = DeviceIdentity::getSoftApSsid();
    doc["savedSsid"] = hasSaved ? savedSsid : "";
    doc["ip"] = _activeIp;
    doc["mdns"] = String(WIFI_MDNS_HOST) + ".local";
    doc["mac"] = _isStaMode ? DeviceIdentity::getWifiStaMac() : DeviceIdentity::getWifiApMac();
    doc["portalDetected"] = cp.detected;
    doc["portalUrl"] = cp.portalUrl;
    doc["portalSummary"] = cp.summary;

    String response;
    serializeJson(doc, response);
    _server.send(200, "application/json", response);
}

void BarcodeWebServer::handleWifiScan() {
    touchClientActivity();
    if (!_isStaMode) WiFi.mode(WIFI_AP_STA);

    const int n = WiFi.scanNetworks(false, false);
    struct ApEntry { String ssid; int rssi; bool secured; };
    std::vector<ApEntry> list;

    for (int i = 0; i < n; i++) {
        String s = WiFi.SSID(i);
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

    for (size_t i = 0; i < list.size(); i++) {
        for (size_t j = i + 1; j < list.size(); j++) {
            if (list[j].rssi > list[i].rssi) {
                ApEntry tmp = list[i];
                list[i] = list[j];
                list[j] = tmp;
            }
        }
    }

    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    const size_t limit = min(list.size(), static_cast<size_t>(WIFI_SCAN_MAX_RESULTS));
    for (size_t i = 0; i < limit; i++) {
        JsonObject obj = arr.add<JsonObject>();
        obj["ssid"] = list[i].ssid;
        obj["rssi"] = list[i].rssi;
        obj["secured"] = list[i].secured;
    }

    String response;
    serializeJson(doc, response);
    _server.send(200, "application/json", response);
}

void BarcodeWebServer::handleWifiConfig() {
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

    const bool clear = doc["clear"] | false;
    const bool reconnectOnly = doc["reconnect"] | false;
    String ssid = doc["ssid"] | "";
    String pass = doc["pass"] | "";
    ssid.trim();

    if (clear) {
        Storage.clearWifiCredentials();
    } else if (!reconnectOnly && ssid.length() > 0) {
        Storage.saveWifiCredentials(ssid, pass);
    }

    _needsReconnect = true;
    _server.send(200, "application/json", "{\"success\":true}");
}

void BarcodeWebServer::handleWifiPortalGet() {
    touchClientActivity();
    CaptivePortalStatus cp = _isStaMode ? PortalProbe.probe() : PortalProbe.getStatus();
    JsonDocument doc;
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
    _server.send(200, "application/json", out);
}

void BarcodeWebServer::handleWifiPortalAccept() {
    touchClientActivity();
    String msg;
    const bool ok = PortalProbe.tryAutoAccept(msg);
    const CaptivePortalStatus &cp = PortalProbe.getStatus();
    JsonDocument doc;
    doc["success"] = ok;
    doc["detected"] = cp.detected;
    doc["message"] = msg;
    doc["portalUrl"] = cp.portalUrl;
    String out;
    serializeJson(doc, out);
    _server.send(200, "application/json", out);
}

void BarcodeWebServer::handleWifiPortalSubmit() {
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
    String msg;
    const bool ok = PortalProbe.submitCustom(doc["url"] | "", doc["method"] | "POST", doc["body"] | "", msg);
    const CaptivePortalStatus &cp = PortalProbe.getStatus();
    JsonDocument resp;
    resp["success"] = ok;
    resp["detected"] = cp.detected;
    resp["message"] = msg;
    resp["portalUrl"] = cp.portalUrl;
    String out;
    serializeJson(resp, out);
    _server.send(200, "application/json", out);
}
