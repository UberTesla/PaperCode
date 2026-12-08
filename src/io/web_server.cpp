#include "web_server.h"
#include "web_ui.h"
#include "../config/app_config.h"
#include <ESPmDNS.h>

BarcodeWebServer WebManager;

BarcodeWebServer::BarcodeWebServer()
    : _server(HTTP_PORT),
      _running(false),
      _isStaMode(false),
      _portalBridgeAp(false),
      _shouldExitWifi(false),
      _needsPreview(false),
      _needsReconnect(false),
      _needsSettingsRefresh(false),
      _needsPortalUiRefresh(false),
      _lastClientMs(0) {}

void BarcodeWebServer::stop() {
    if (!_running) return;

    _server.stop();
    if (!_isStaMode || _portalBridgeAp) {
        _dnsServer.stop();
        WiFi.softAPdisconnect(true);
    }
    if (_isStaMode) {
        MDNS.end();
        WiFi.disconnect(true);
    }
    WiFi.mode(WIFI_OFF);

    _running = false;
    _isStaMode = false;
    _portalBridgeAp = false;
    _shouldExitWifi = false;
    _needsPreview = false;
    _needsReconnect = false;
    _needsSettingsRefresh = false;
    _needsPortalUiRefresh = false;
    _lastClientMs = 0;
    _activeSsid = "";
    _activeIp = "";
    _targetSsid = "";

    Serial.println("[WIFI] Wi-Fi stopped.");
}

void BarcodeWebServer::handle() {
    if (!_running) return;
    if (!_isStaMode || _portalBridgeAp) {
        _dnsServer.processNextRequest();
    }
    _server.handleClient();
}

void BarcodeWebServer::touchClientActivity() {
    _lastClientMs = millis();
}

int BarcodeWebServer::getApClientCount() const {
    if (!_running || (_isStaMode && !_portalBridgeAp)) return 0;
    return static_cast<int>(WiFi.softAPgetStationNum());
}

bool BarcodeWebServer::hasActiveClient() const {
    if (!_running) return false;
    if ((!_isStaMode || _portalBridgeAp) && WiFi.softAPgetStationNum() > 0) {
        return true;
    }
    return (_lastClientMs != 0 && (millis() - _lastClientMs) < WIFI_CLIENT_ACTIVE_MS);
}

void BarcodeWebServer::registerHandlers() {
    _server.on("/", HTTP_GET, std::bind(&BarcodeWebServer::handleRoot, this));
    _server.on("/api/queue", HTTP_GET, std::bind(&BarcodeWebServer::handleQueue, this));
    _server.on("/api/state", HTTP_GET, std::bind(&BarcodeWebServer::handleQueue, this));
    _server.on("/api/add", HTTP_POST, std::bind(&BarcodeWebServer::handleAdd, this));
    _server.on("/api/delete", HTTP_POST, std::bind(&BarcodeWebServer::handleDelete, this));
    _server.on("/api/reorder", HTTP_POST, std::bind(&BarcodeWebServer::handleReorder, this));
    _server.on("/api/select", HTTP_POST, std::bind(&BarcodeWebServer::handleSelect, this));
    _server.on("/api/save", HTTP_POST, std::bind(&BarcodeWebServer::handleSave, this));
    _server.on("/api/export", HTTP_GET, std::bind(&BarcodeWebServer::handleExport, this));
    _server.on("/api/import", HTTP_POST, std::bind(&BarcodeWebServer::handleImport, this));
    _server.on("/api/restart", HTTP_POST, std::bind(&BarcodeWebServer::handleRestart, this));

    // Wi-Fi STA configuration & captive portal endpoints
    _server.on("/api/wifi/status", HTTP_GET, std::bind(&BarcodeWebServer::handleWifiStatus, this));
    _server.on("/api/wifi/scan", HTTP_GET, std::bind(&BarcodeWebServer::handleWifiScan, this));
    _server.on("/api/wifi/config", HTTP_POST, std::bind(&BarcodeWebServer::handleWifiConfig, this));
    _server.on("/api/wifi/ap.mobileconfig", HTTP_GET, std::bind(&BarcodeWebServer::handleWifiApMobileConfig, this));
    _server.on("/api/wifi/portal", HTTP_GET, std::bind(&BarcodeWebServer::handleWifiPortalGet, this));
    _server.on("/api/wifi/portal/accept", HTTP_POST, std::bind(&BarcodeWebServer::handleWifiPortalAccept, this));
    _server.on("/api/wifi/portal/submit", HTTP_POST, std::bind(&BarcodeWebServer::handleWifiPortalSubmit, this));

    registerLibraryHandlers();

    // Captive Portal Detection redirects (SoftAP mode)
    _server.on("/generate_204", std::bind(&BarcodeWebServer::handleCaptivePortal, this));
    _server.on("/hotspot-detect.html", std::bind(&BarcodeWebServer::handleCaptivePortal, this));
    _server.on("/canonical.html", std::bind(&BarcodeWebServer::handleCaptivePortal, this));
    _server.on("/connecttest.txt", std::bind(&BarcodeWebServer::handleCaptivePortal, this));

    _server.onNotFound([this]() {
        if (!_isStaMode || (_portalBridgeAp && _server.client().localIP() == WiFi.softAPIP())) {
            handleCaptivePortal();
        } else {
            _server.send(404, "text/plain", "Not Found");
        }
    });
}

void BarcodeWebServer::handleCaptivePortal() {
    _server.sendHeader("Location", String("http://") + WIFI_PORTAL_IP + "/", true);
    _server.send(302, "text/plain", "");
}

void BarcodeWebServer::handleRoot() {
    touchClientActivity();
    _server.send_P(200, "text/html", INDEX_HTML);
}
