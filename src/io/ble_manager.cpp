#include "ble_manager.h"
#include "device_identity.h"
#include "../config/app_config.h"
#include <NimBLEDevice.h>
#if BLE_USE_STATIC_RANDOM_ADDR
#include "nimble/nimble/host/include/host/ble_hs_pvcy.h"
#endif

BleManager BleSync;

static portMUX_TYPE s_bleMux = portMUX_INITIALIZER_UNLOCKED;
static NimBLECharacteristic *s_txChar = nullptr;

class BleServerCallbacks : public NimBLEServerCallbacks {
    void onConnect(NimBLEServer *pServer, ble_gap_conn_desc *desc) override {
        BleSync.setPeerMtu(desc ? pServer->getPeerMTU(desc->conn_handle) : BLE_ATT_DEFAULT_MTU);
        BleSync.setConnectedState(true);
    }
    void onDisconnect(NimBLEServer *pServer) override {
        (void)pServer;
        BleSync.setPeerMtu(BLE_ATT_DEFAULT_MTU);
        BleSync.setConnectedState(false);
        if (BleSync.isRunning()) {
            NimBLEDevice::startAdvertising();
        }
    }
    void onMTUChange(uint16_t MTU, ble_gap_conn_desc *desc) override {
        (void)desc;
        BleSync.setPeerMtu(MTU);
        Serial.printf("[BLE] Negotiated MTU: %u\n", static_cast<unsigned int>(MTU));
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
      _peerMtu(BLE_ATT_DEFAULT_MTU),
      _shouldExitBle(false),
      _needsPreview(false),
      _needsSettingsRefresh(false),
      _hasPendingCmd(false),
      _captureOut(nullptr) {}

bool BleManager::start() {
    if (_running) return true;
    _shouldExitBle = false;
    _needsPreview = false;
    _needsSettingsRefresh = false;
    _connected = false;
    _connChanged = false;
    _peerMtu = BLE_ATT_DEFAULT_MTU;
    _rxAccum = "";
    _pendingCmd = "";
    _hasPendingCmd = false;

    const String devName = DeviceIdentity::getBleDeviceName();
    NimBLEDevice::init(devName.c_str());
#if BLE_USE_STATIC_RANDOM_ADDR
    uint8_t staticAddrLe[6] = {0};
    DeviceIdentity::getBleStaticAddrLe(staticAddrLe);
    NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_RANDOM);
#if MYNEWT_VAL(BLE_HOST_BASED_PRIVACY)
    ble_hs_pvcy_rpa_config(NIMBLE_HOST_DISABLE_PRIVACY);
#endif
    const int addrRc = ble_hs_id_set_rnd(staticAddrLe);
    if (addrRc != 0) {
        Serial.printf("[BLE] Warning: ble_hs_id_set_rnd failed (rc=%d), falling back to public addr.\n", addrRc);
        NimBLEDevice::setOwnAddrType(BLE_OWN_ADDR_PUBLIC);
    }
#endif
    NimBLEDevice::setDeviceName(devName.c_str());
    NimBLEDevice::setPower(ESP_PWR_LVL_P9);
    NimBLEDevice::setMTU(BLE_DEFAULT_MTU);

    NimBLEServer *pServer = NimBLEDevice::createServer();
    pServer->setCallbacks(&s_serverCb, false);

    NimBLEService *pService = pServer->createService(BLE_NUS_SERVICE_UUID);
    s_txChar = pService->createCharacteristic(BLE_NUS_TX_UUID, NIMBLE_PROPERTY::NOTIFY);
    NimBLECharacteristic *pRx = pService->createCharacteristic(
        BLE_NUS_RX_UUID, NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_NR
    );
    pRx->setCallbacks(&s_rxCb);
    pService->start();
    pServer->start();

    NimBLEAdvertising *pAdv = NimBLEDevice::getAdvertising();
    pAdv->reset();
    pAdv->addServiceUUID(BLE_NUS_SERVICE_UUID);
    pAdv->setScanResponse(true);
    pAdv->setAdvertisementType(BLE_GAP_CONN_MODE_UND);
    pAdv->setMinInterval(BLE_ADV_MIN_INTERVAL);
    pAdv->setMaxInterval(BLE_ADV_MAX_INTERVAL);
    pAdv->start();

    _running = true;
    Serial.printf("[BLE] NimBLE NUS advertising as '%s' (MAC %s, svc handle 0x%04X)\n",
                  devName.c_str(), DeviceIdentity::getBleMac().c_str(), pService->getHandle());
    return true;
}

void BleManager::stop() {
    if (!_running) return;
    _running = false;
    s_txChar = nullptr;
    NimBLEDevice::stopAdvertising();
    NimBLEDevice::deinit(true);
    _connected = false;
    _peerMtu = BLE_ATT_DEFAULT_MTU;
    Serial.println("[BLE] Stopped and released radio.");
}

void BleManager::setConnectedState(bool connected) {
    _connected = connected;
    _connChanged = true;
    Serial.printf("[BLE] Client %s\n", connected ? "connected" : "disconnected");
}

void BleManager::setPeerMtu(uint16_t mtu) {
    _peerMtu = (mtu >= BLE_ATT_DEFAULT_MTU) ? mtu : BLE_ATT_DEFAULT_MTU;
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
    if (_captureOut != nullptr) {
        *_captureOut = payload;
        return;
    }
    if (!s_txChar || !_connected) return;
    String framed = payload + "\n";
    const size_t total = framed.length();
    const size_t mtuPayload = (_peerMtu > BLE_ATT_HEADER_BYTES)
                                  ? static_cast<size_t>(_peerMtu - BLE_ATT_HEADER_BYTES)
                                  : static_cast<size_t>(BLE_MIN_CHUNK_SIZE);
    const size_t maxChunk = min(static_cast<size_t>(BLE_TX_CHUNK_SIZE), mtuPayload);

    size_t offset = 0;
    while (offset < total && _connected) {
        size_t chunk = min(maxChunk, total - offset);
        s_txChar->setValue(reinterpret_cast<const uint8_t *>(framed.c_str() + offset), chunk);
        s_txChar->notify();
        offset += chunk;
        if (offset < total) {
            delay(BLE_TX_CHUNK_DELAY_MS);
        }
    }
}
