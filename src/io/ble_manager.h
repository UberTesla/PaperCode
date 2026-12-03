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

    void appendRxBytes(const char *data, size_t len);
    void setConnectedState(bool connected);

private:
    bool _running;
    volatile bool _connected;
    volatile bool _connChanged;
    bool _shouldExitBle;
    bool _needsPreview;

    String _rxAccum;
    String _pendingCmd;
    bool _hasPendingCmd;

    void processCommand(const String &raw);
    void processJsonCommand(const String &jsonStr);
    void sendQueueResponse();
    void sendWifiStatusResponse();
    void sendAck(const char *cmd, bool ok, const char *msg = nullptr);
    void sendResponse(const String &payload);
};

extern BleManager BleSync;
