#include "ble_manager.h"
#include "../config/app_config.h"
#include <NimBLEDevice.h>

BleManager BleSync;

static portMUX_TYPE s_bleMux = portMUX_INITIALIZER_UNLOCKED;
static NimBLECharacteristic *s_txChar = nullptr;

class BleServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer *pServer) override {
        (void)pServer;
        BleSync.setConnectedState(true);
    }
    void onDisconnect(NimBLEServer *pServer) override {
        (void)pServer;
        BleSync.setConnectedState(false);
        if (BleSync.isRunning()) {
            NimBLEDevice::startAdvertising();
        }
    }
};

class BleRxCallbacks : public NimBLECharacteristicCallbacks {
    void onWrite(NimBLECharacteristic *pChar) override {
        std::string val = pChar->getValue();
        if (!val.empty()) {
            BleSync.appendRxBytes(val.data(), val.size());
        }
    }
};

static BleServerCallbacks s_serverCb;
static BleRxCallbacks s_rxCb;

BleManager::BleManager()
    : _running(false),
      _connected(false),
      _connChanged(false),
      _shouldExitBle(false),
      _needsPreview(false),
      _hasPendingCmd(false) {}

bool BleManager::start() {
    if (_running) return true;
    _shouldExitBle = false;
    _needsPreview = false;
    _connected = false;
    _connChanged = false;
    _rxAccum = "";
    _pendingCmd = "";
    _hasPendingCmd = false;

    NimBLEDevice::init(BLE_DEVICE_NAME);
    NimBLEDevice::setMTU(256);

    NimBLEServer *pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(&s_serverCb);

    NimBLEService *pService = pServer->createService(BLE_NUS_SERVICE_UUID);
    s_txChar = pService->createCharacteristic(BLE_NUS_TX_UUID, NIMBLE_PROPERTY::NOTIFY);
    NimBLECharacteristic *pRx = pService->createCharacteristic(
        BLE_NUS_RX_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
    );
    pRx->setCallbacks(&s_rxCb);
    pService->start();

    NimBLEAdvertising *pAdv = NimBLEDevice::getAdvertising();
    pAdv->addServiceUUID(BLE_NUS_SERVICE_UUID);
    pAdv->setScanResponse(true);
    pAdv->start();

    _running = true;
    Serial.printf("[BLE] NimBLE NUS advertising as '%s'\n", BLE_DEVICE_NAME);
    return true;
}

void BleManager::stop() {
    if (!_running) return;
    _running = false;
    s_txChar = nullptr;
    NimBLEDevice::stopAdvertising();
    NimBLEDevice::deinit(true);
    _connected = false;
    Serial.println("[BLE] Stopped and released radio.");
}

void BleManager::setConnectedState(bool connected) {
    _connected = connected;
    _connChanged = true;
    Serial.printf("[BLE] Client %s\n", connected ? "connected" : "disconnected");
}

bool BleManager::consumeConnectionChanged() {
    if (!_connChanged) return false;
    _connChanged = false;
    return true;
}

void BleManager::appendRxBytes(const char *data, size_t len) {
    portENTER_CRITICAL(&s_bleMux);
    for (size_t i = 0; i < len; i++) {
        char c = data[i];
        if (c == '\r') continue;
        if (c == '\n') {
            if (_rxAccum.length() > 0 && !_hasPendingCmd) {
                _pendingCmd = _rxAccum;
                _hasPendingCmd = true;
            }
            _rxAccum = "";
        } else if (_rxAccum.length() < BLE_MAX_RX_BYTES) {
            _rxAccum += c;
        }
    }
    portEXIT_CRITICAL(&s_bleMux);
}

void BleManager::handle() {
    if (!_running) return;

    String cmd;
    bool hasCmd = false;
    portENTER_CRITICAL(&s_bleMux);
    if (_hasPendingCmd) {
        cmd = _pendingCmd;
        _pendingCmd = "";
        _hasPendingCmd = false;
        hasCmd = true;
    }
    portEXIT_CRITICAL(&s_bleMux);

    if (hasCmd) {
        processCommand(cmd);
    }
}

void BleManager::sendResponse(const String &payload) {
    if (!s_txChar || !_connected) return;
    String framed = payload + "\n";
    const size_t total = framed.length();
    size_t offset = 0;
    while (offset < total && _connected) {
        size_t chunk = min(static_cast<size_t>(BLE_TX_CHUNK_SIZE), total - offset);
        s_txChar->setValue(reinterpret_cast<const uint8_t *>(framed.c_str() + offset), chunk);
        s_txChar->notify();
        offset += chunk;
        if (offset < total) {
            delay(BLE_TX_CHUNK_DELAY_MS);
        }
    }
}
