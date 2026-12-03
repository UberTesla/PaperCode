#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

class BarcodeWebServer {
public:
    BarcodeWebServer();
    void start();
    void stop();
    void handle();

    bool isRunning() const { return _running; }
    bool isStaMode() const { return _isStaMode; }
    String getConnectedSsid() const { return _activeSsid; }
    String getIpAddress() const { return _activeIp; }

    bool shouldExitWifi() const { return _shouldExitWifi; }
    void clearExitFlag() { _shouldExitWifi = false; }

    bool shouldPreview() const { return _needsPreview; }
    void clearPreviewFlag() { _needsPreview = false; }

    bool shouldReconnectWifi() const { return _needsReconnect; }
    void clearReconnectFlag() { _needsReconnect = false; }

private:
    WebServer _server;
    DNSServer _dnsServer;
    bool _running;
    bool _isStaMode;
    bool _shouldExitWifi;
    bool _needsPreview;
    bool _needsReconnect;
    String _activeSsid;
    String _activeIp;

    bool startSta(const String &ssid, const String &pass);
    void startSoftAp();

    void registerHandlers();
    void handleRoot();
    void handleQueue();
    void handleAdd();
    void handleDelete();
    void handleReorder();
    void handleSelect();
    void handleSave();
    void handleExport();
    void handleImport();
    void handleRestart();
    void handleCaptivePortal();

    void handleWifiStatus();
    void handleWifiScan();
    void handleWifiConfig();
};

extern BarcodeWebServer WebManager;
