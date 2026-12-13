#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>

class BarcodeWebServer {
public:
    BarcodeWebServer();
    void start();
    void startSoftApOnly();
    bool startStaOnly(const String &preferredSsid, String &outFailedSsid);
    bool startStaOrFallback();
    void stop();
    void handle();

    bool isRunning() const { return _running; }
    bool isStaMode() const { return _isStaMode; }
    bool isPortalBridgeAp() const { return _portalBridgeAp; }
    bool hasActiveClient() const;
    int getApClientCount() const;
    String getConnectedSsid() const { return _activeSsid; }
    String getIpAddress() const { return _activeIp; }
    bool retryCaptivePortalAutoAccept();

    bool shouldExitWifi() const { return _shouldExitWifi; }
    void clearExitFlag() { _shouldExitWifi = false; }

    bool shouldPreview() const { return _needsPreview; }
    void clearPreviewFlag() { _needsPreview = false; }

    bool shouldReconnectWifi() const { return _needsReconnect; }
    void clearReconnectFlag() { _needsReconnect = false; }

    bool shouldRefreshSettings() const { return _needsSettingsRefresh; }
    void clearSettingsRefreshFlag() { _needsSettingsRefresh = false; }

    bool shouldRefreshPortalUi() const { return _needsPortalUiRefresh; }
    void clearPortalUiRefreshFlag() { _needsPortalUiRefresh = false; }

private:
    WebServer _server;
    DNSServer _dnsServer;
    bool _running;
    bool _isStaMode;
    bool _portalBridgeAp;
    bool _shouldExitWifi;
    bool _needsPreview;
    bool _needsReconnect;
    bool _needsSettingsRefresh;
    bool _needsPortalUiRefresh;
    uint32_t _lastClientMs;
    String _activeSsid;
    String _activeIp;
    String _targetSsid;

    bool startSta(const String &ssid, const String &pass);
    void startSoftAp();
    void enablePortalBridgeAp();
    void disablePortalBridgeAp();
    void touchClientActivity();

    void registerHandlers();
    void registerLibraryHandlers();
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
    void handleWifiApMobileConfig();
    void handleWifiPortalGet();
    void handleWifiPortalAccept();
    void handleWifiPortalSubmit();

    void handleLibraryUpsert();
    void handleLibraryDelete();
    void handleItemCount();
    void handleCountsReset();
    void handlePlaylistUpsert();
    void handlePlaylistDelete();
    void handlePlaylistLoad();
    void handleQueueAdd();
    void handleQueueClear();
    void handleSettingsGet();
    void handleSettingsSet();
};

extern BarcodeWebServer WebManager;
