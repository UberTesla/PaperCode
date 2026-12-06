#pragma once

#include <Arduino.h>

class BleManager {
public:
    BleManager();
    bool start();
    void stop();
    void handle();

    bool isRunning() const { return _running; }
    bool isConnected() const { return _connected; }
    bool consumeConnectionChanged();

    bool shouldExitBle() const { return _shouldExitBle; }
    void clearExitFlag() { _shouldExitBle = false; }

    bool shouldPreview() const { return _needsPreview; }
    void clearPreviewFlag() { _needsPreview = false; }

    bool shouldRefreshSettings() const { return _needsSettingsRefresh; }
    void clearSettingsRefreshFlag() { _needsSettingsRefresh = false; }

    void appendRxBytes(const char *data, size_t len);
    void setConnectedState(bool connected);
    void setPeerMtu(uint16_t mtu);

    String executeExternalJson(const String &jsonStr);

private:
    bool _running;
    volatile bool _connected;
    volatile bool _connChanged;
    volatile uint16_t _peerMtu;
    bool _shouldExitBle;
    bool _needsPreview;
    bool _needsSettingsRefresh;

    String _rxAccum;
    String _pendingCmd;
    bool _hasPendingCmd;
    String *_captureOut;

    void processCommand(const String &raw);
    void processJsonCommand(const String &jsonStr);
    bool processExtendedJsonCommand(const String &cmd, const String &jsonStr);
    void sendQueueResponse(bool includeItems);
    void sendWifiStatusResponse();
    void sendSettingsResponse();
    void sendPortalStatusResponse(const char *cmdName, bool ok, const String &msg);
    void sendAck(const char *cmd, bool ok, const char *msg = nullptr);
    void sendResponse(const String &payload);
};

extern BleManager BleSync;
