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
    _portalBridgeAp = false;
    _shouldExitWifi = false;
    _needsPreview = false;
    _needsReconnect = false;
    _needsSettingsRefresh = false;
    _needsPortalUiRefresh = false;
    _targetSsid = "";
    _lastClientMs = 0;
    PortalProbe.reset();

    startSoftAp();
    registerHandlers();
    _server.begin();
    _running = true;
}

bool BarcodeWebServer::startStaOnly(const String &preferredSsid, String &outFailedSsid) {
    const String targetSsid = (preferredSsid.length() > 0) ? preferredSsid : _targetSsid;
    if (_running) stop();
    _portalBridgeAp = false;
    _shouldExitWifi = false;
    _needsPreview = false;
    _needsReconnect = false;
    _needsSettingsRefresh = false;
    _needsPortalUiRefresh = false;
    _targetSsid = "";
    _lastClientMs = 0;
    PortalProbe.reset();
    outFailedSsid = "";

    const std::vector<SavedWifiNetwork> saved = Storage.loadSavedWifiNetworks();
    bool connectedSta = false;

    if (targetSsid.length() > 0) {
        outFailedSsid = targetSsid;
        String pass;
        if (Storage.findSavedWifiPassword(targetSsid, pass)) {
            connectedSta = startSta(targetSsid, pass);
        }
    } else if (saved.size() == 1) {
        outFailedSsid = saved[0].ssid;
        connectedSta = startSta(saved[0].ssid, saved[0].pass);
    } else if (saved.size() > 1) {
        WiFi.mode(WIFI_STA);
        WiFi.disconnect(true);
        const int n = WiFi.scanNetworks(false, false);
        struct Match { size_t idx; int rssi; };
        std::vector<Match> matches;
        for (size_t sIdx = 0; sIdx < saved.size(); sIdx++) {
            int bestRssi = -999;
            for (int i = 0; i < n; i++) {
                if (WiFi.SSID(i) == saved[sIdx].ssid && WiFi.RSSI(i) > bestRssi) {
                    bestRssi = WiFi.RSSI(i);
                }
            }
            if (bestRssi > -999) matches.push_back({sIdx, bestRssi});
        }
        WiFi.scanDelete();
        for (size_t i = 0; i < matches.size(); i++) {
            for (size_t j = i + 1; j < matches.size(); j++) {
                if (matches[j].rssi > matches[i].rssi) {
                    Match tmp = matches[i];
                    matches[i] = matches[j];
                    matches[j] = tmp;
                }
            }
        }
        for (const auto &m : matches) {
            if (outFailedSsid.length() == 0) outFailedSsid = saved[m.idx].ssid;
            if (startSta(saved[m.idx].ssid, saved[m.idx].pass)) {
                connectedSta = true;
                break;
            }
        }
        if (!connectedSta && matches.empty()) {
            outFailedSsid = saved[0].ssid;
            connectedSta = startSta(saved[0].ssid, saved[0].pass);
        }
    }

    if (!connectedSta) {
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        return false;
    }

    outFailedSsid = "";
    registerHandlers();
    _server.begin();
    _running = true;
    return true;
}

bool BarcodeWebServer::startStaOrFallback() {
    String failedSsid;
    if (startStaOnly("", failedSsid)) return true;
    startSoftAp();
    registerHandlers();
    _server.begin();
    _running = true;
    return false;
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
    if (PortalProbe.getStatus().detected) {
        String autoMsg;
        const bool cleared = PortalProbe.tryAutoAccept(autoMsg);
        Serial.printf("[PORTAL] Auto-accept attempt -> %s (%s)\n", cleared ? "OK" : "ACTIVE", autoMsg.c_str());
        if (!cleared && PortalProbe.getStatus().detected) {
            enablePortalBridgeAp();
        }
    }
    return true;
}

static String configureSoftAp(DNSServer &dns) {
    const String apSsid = DeviceIdentity::getSoftApSsid();
    IPAddress apIP;
    IPAddress netMsk;
    apIP.fromString(WIFI_PORTAL_IP);
    netMsk.fromString(WIFI_AP_SUBNET_MASK);
    WiFi.softAPConfig(apIP, apIP, netMsk);
    WiFi.softAP(apSsid.c_str(), WIFI_AP_PASS, WIFI_AP_CHANNEL);
    dns.start(DNS_PORT, "*", apIP);
    return apSsid;
}

void BarcodeWebServer::startSoftAp() {
    WiFi.mode(WIFI_AP);
    _portalBridgeAp = false;
    _isStaMode = false;
    _activeSsid = configureSoftAp(_dnsServer);
    _activeIp = WiFi.softAPIP().toString();
    Serial.printf("[WIFI] Offline AP started: %s (IP: %s, MAC: %s)\n",
                  _activeSsid.c_str(), _activeIp.c_str(), DeviceIdentity::getWifiApMac().c_str());
}

void BarcodeWebServer::enablePortalBridgeAp() {
    WiFi.mode(WIFI_AP_STA);
    const String apSsid = configureSoftAp(_dnsServer);
    _portalBridgeAp = true;
    Serial.printf("[PORTAL] Bridge AP started: %s (%s) while STA connected to %s\n",
                  apSsid.c_str(), WiFi.softAPIP().toString().c_str(), _activeSsid.c_str());
}

void BarcodeWebServer::disablePortalBridgeAp() {
    if (!_portalBridgeAp) return;
    _dnsServer.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_STA);
    _portalBridgeAp = false;
    _needsPortalUiRefresh = true;
    Serial.println("[PORTAL] Captive portal cleared; bridge AP disabled.");
}

bool BarcodeWebServer::retryCaptivePortalAutoAccept() {
    String msg;
    const bool ok = PortalProbe.tryAutoAccept(msg);
    Serial.printf("[PORTAL] Manual retry -> %s (%s)\n", ok ? "OK" : "ACTIVE", msg.c_str());
    if (ok && _portalBridgeAp) disablePortalBridgeAp();
    return ok;
}

void BarcodeWebServer::handleWifiStatus() {
    touchClientActivity();
    const std::vector<SavedWifiNetwork> saved = Storage.loadSavedWifiNetworks();
    const CaptivePortalStatus &cp = PortalProbe.getStatus();

    JsonDocument doc;
    doc["mode"] = _isStaMode ? "sta" : "ap";
    doc["ssid"] = _activeSsid;
    doc["apSsid"] = DeviceIdentity::getSoftApSsid();
    doc["apPass"] = WIFI_AP_PASS;
    doc["savedSsid"] = saved.empty() ? "" : saved[0].ssid;
    JsonArray netArr = doc["savedNetworks"].to<JsonArray>();
    for (const auto &net : saved) {
        JsonObject o = netArr.add<JsonObject>();
        o["ssid"] = net.ssid;
        o["hasPass"] = net.pass.length() > 0;
    }
    doc["ip"] = _activeIp;
    doc["mdns"] = String(WIFI_MDNS_HOST) + ".local";
    doc["mac"] = _isStaMode ? DeviceIdentity::getWifiStaMac() : DeviceIdentity::getWifiApMac();
    doc["portalDetected"] = cp.detected;
    doc["portalBridgeAp"] = _portalBridgeAp;
    if (_portalBridgeAp) doc["apIp"] = WIFI_PORTAL_IP;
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
    const bool saveOnly = doc["saveOnly"] | false;
    String removeSsid = doc["removeSsid"] | "";
    String connectSsid = doc["connectSsid"] | "";
    String ssid = doc["ssid"] | "";
    String pass = doc["pass"] | "";
    removeSsid.trim();
    connectSsid.trim();
    ssid.trim();

    if (clear) {
        Storage.clearWifiCredentials();
        _needsReconnect = true;
    } else if (removeSsid.length() > 0) {
        Storage.removeWifiNetwork(removeSsid);
    } else if (connectSsid.length() > 0) {
        String foundPass;
        if (!Storage.findSavedWifiPassword(connectSsid, foundPass)) {
            _server.send(404, "application/json", "{\"error\":\"Saved network not found\"}");
            return;
        }
        Storage.saveWifiNetwork(connectSsid, foundPass);
        _targetSsid = connectSsid;
        _needsReconnect = true;
    } else if (reconnectOnly) {
        _needsReconnect = true;
    } else if (ssid.length() > 0) {
        Storage.saveWifiNetwork(ssid, pass);
        if (!saveOnly) {
            _targetSsid = ssid;
            _needsReconnect = true;
        }
    }

    _server.send(200, "application/json", "{\"success\":true}");
}

void BarcodeWebServer::handleWifiPortalGet() {
    touchClientActivity();
    CaptivePortalStatus cp = _isStaMode ? PortalProbe.probe() : PortalProbe.getStatus();
    if (_portalBridgeAp && !cp.detected) disablePortalBridgeAp();
    JsonDocument doc;
    doc["checked"] = cp.checked;
    doc["detected"] = cp.detected;
    doc["portalBridgeAp"] = _portalBridgeAp;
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
    if (_portalBridgeAp && !cp.detected) disablePortalBridgeAp();
    JsonDocument doc;
    doc["success"] = ok;
    doc["detected"] = cp.detected;
    doc["portalBridgeAp"] = _portalBridgeAp;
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
    if (_portalBridgeAp && !cp.detected) disablePortalBridgeAp();
    JsonDocument resp;
    resp["success"] = ok;
    resp["detected"] = cp.detected;
    resp["portalBridgeAp"] = _portalBridgeAp;
    resp["message"] = msg;
    resp["portalUrl"] = cp.portalUrl;
    String out;
    serializeJson(resp, out);
    _server.send(200, "application/json", out);
}

namespace {

String xmlEscape(const String &in) {
    String out;
    out.reserve(in.length() + 16);
    for (size_t i = 0; i < in.length(); i++) {
        const char c = in.charAt(i);
        if (c == '&') out += "&amp;";
        else if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '"') out += "&quot;";
        else if (c == '\'') out += "&apos;";
        else out += c;
    }
    return out;
}

}  // namespace

void BarcodeWebServer::handleWifiApMobileConfig() {
    touchClientActivity();
    const String apSsid = xmlEscape(DeviceIdentity::getSoftApSsid());
    const String apPass = xmlEscape(WIFI_AP_PASS);
    const String suffix = DeviceIdentity::getMacSuffix();
    String xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                 "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" \"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">\n"
                 "<plist version=\"1.0\"><dict>\n"
                 "<key>PayloadContent</key><array><dict>\n"
                 "<key>AutoJoin</key><true/>\n"
                 "<key>EncryptionType</key><string>WPA2</string>\n"
                 "<key>HIDDEN_NETWORK</key><false/>\n"
                 "<key>Password</key><string>" + apPass + "</string>\n"
                 "<key>PayloadDescription</key><string>Connect to PaperCode AP</string>\n"
                 "<key>PayloadDisplayName</key><string>" + apSsid + "</string>\n"
                 "<key>PayloadIdentifier</key><string>com.papercode.wifi." + suffix + "</string>\n"
                 "<key>PayloadType</key><string>com.apple.wifi.managed</string>\n"
                 "<key>PayloadUUID</key><string>8D2A1F00-4E31-4B10-9F00-00000000" + suffix + "</string>\n"
                 "<key>PayloadVersion</key><integer>1</integer>\n"
                 "<key>ProxyType</key><string>None</string>\n"
                 "<key>SSID_STR</key><string>" + apSsid + "</string>\n"
                 "</dict></array>\n"
                 "<key>PayloadDisplayName</key><string>PaperCode Wi-Fi (" + apSsid + ")</string>\n"
                 "<key>PayloadIdentifier</key><string>com.papercode.profile." + suffix + "</string>\n"
                 "<key>PayloadRemovalDisallowed</key><false/>\n"
                 "<key>PayloadType</key><string>Configuration</string>\n"
                 "<key>PayloadUUID</key><string>8D2A1F00-4E31-4B10-9F01-00000000" + suffix + "</string>\n"
                 "<key>PayloadVersion</key><integer>1</integer>\n"
                 "</dict></plist>\n";
    _server.sendHeader("Content-Disposition", "attachment; filename=\"papercode-wifi.mobileconfig\"");
    _server.send(200, "application/x-apple-aspen-config", xml);
}
