#ifdef PAPERCODE_EMULATOR

#include <Arduino.h>
#include <WiFi.h>
#include <Wire.h>
#include <cstdarg>
#include <deque>
#include <string>
#include "config/app_config.h"
#include "config/hardware_pins.h"
#include "io/ble_manager.h"
#include "io/device_identity.h"
#include "io/power_manager.h"
#include "io/web_server.h"
#include "io/wifi_portal_probe.h"
#include "storage/storage_adapter.h"

HardwareSerial Serial;
WiFiClass WiFi;
TwoWire Wire;
PowerManager Power;
BleManager BleSync;
BarcodeWebServer WebManager;
WifiPortalProbe PortalProbe;

namespace {
uint32_t gClockMs = 0;
bool gBootPressed = false;
bool gS3Pressed = false;
bool gTouchDown = false;
int16_t gTouchX = 0;
int16_t gTouchY = 0;
int32_t gBattPct = 85;
bool gCharging = false;
int32_t gSleepState = 0; // 0=awake, 1=light, 2=deep, 3=rebooted
bool gWokeByButton = false;
std::deque<char> gSerialRx;
std::deque<std::string> gSerialTx;
std::string gTxPartial;

void pushTxText(const char *s) {
    if (!s) return;
    for (const char *p = s; *p; p++) {
        if (*p == '\r') continue;
        if (*p == '\n') {
            gSerialTx.push_back(gTxPartial);
            gTxPartial.clear();
        } else {
            gTxPartial.push_back(*p);
        }
    }
}
}  // namespace

uint32_t millis() { return gClockMs; }
void delay(uint32_t ms) { gClockMs += ms; }
void pinMode(uint8_t, uint8_t) {}
void digitalWrite(uint8_t, uint8_t) {}
int digitalRead(uint8_t pin) {
    if (pin == PIN_BTN_BOOT) return gBootPressed ? LOW : HIGH;
    return HIGH;
}

void emuSetClockMs(uint32_t ms) { if (ms > gClockMs) gClockMs = ms; }
void emuResetClock() { gClockMs = 0; }
void emuSetS3State(bool pressed) { gS3Pressed = pressed; }
bool emuReadS3Button() { return gS3Pressed; }
void emuSetBootState(bool pressed) { gBootPressed = pressed; }
void emuSetBatteryState(int32_t pct, bool charging) {
    gBattPct = constrain<int32_t>(pct, 0, 100);
    gCharging = charging;
}
int32_t emuGetSleepState() { return gSleepState; }
void emuSetSleepState(int32_t st) { gSleepState = st; }
void emuSetWokeByButton(bool woke) { gWokeByButton = woke; }
void emuTouchInject(int32_t x, int32_t y, bool pressed) {
    gTouchX = static_cast<int16_t>(x);
    gTouchY = static_cast<int16_t>(y);
    gTouchDown = pressed;
}
bool emuTouchReadPoint(int16_t &outX, int16_t &outY) {
    if (!gTouchDown) return false;
    outX = gTouchX;
    outY = gTouchY;
    return true;
}
void emuPushSerialRx(const char *line) {
    if (!line) return;
    for (const char *p = line; *p; p++) gSerialRx.push_back(*p);
    gSerialRx.push_back('\n');
}
std::string emuPopSerialTx() {
    if (gSerialTx.empty()) return "";
    std::string out = gSerialTx.front();
    gSerialTx.pop_front();
    return out;
}

int HardwareSerial::available() const { return static_cast<int>(gSerialRx.size()); }
int HardwareSerial::read() {
    if (gSerialRx.empty()) return -1;
    const int ch = static_cast<unsigned char>(gSerialRx.front());
    gSerialRx.pop_front();
    return ch;
}
size_t HardwareSerial::print(const char *s) { pushTxText(s); return s ? std::strlen(s) : 0; }
size_t HardwareSerial::print(const String &s) { pushTxText(s.c_str()); return s.length(); }
size_t HardwareSerial::println(const char *s) {
    const size_t n = print(s ? s : "");
    pushTxText("\n");
    return n + 1;
}
size_t HardwareSerial::println(const String &s) { return println(s.c_str()); }
size_t HardwareSerial::printf(const char *fmt, ...) {
    char buf[512];
    va_list args;
    va_start(args, fmt);
    const int n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n > 0) pushTxText(buf);
    return (n > 0) ? static_cast<size_t>(n) : 0;
}

// PowerManager non-frontlight methods (frontlight comes from src/io/power_frontlight.cpp)
PowerManager::PowerManager()
    : _frontlight(DEFAULT_FRONTLIGHT), _frontlightPct(0),
      _lightPresets{DEFAULT_LIGHT_PRESET_1, DEFAULT_LIGHT_PRESET_2, DEFAULT_LIGHT_PRESET_3},
      _activeSlot(0), _lastOnSlot(1), _lastOnPwm(percentToPwm(DEFAULT_LIGHT_PRESET_1)),
      _restoreOnNextPress(false), _autoDimState(AUTODIM_ACTIVE), _outputPwm(0) {}
bool PowerManager::begin() { setFrontlight(DEFAULT_FRONTLIGHT); return true; }
bool PowerManager::readBQ27220Word(uint8_t, uint16_t &) { return false; }
bool PowerManager::readBQ25896Reg(uint8_t, uint8_t &) { return false; }
PowerStatus PowerManager::readPowerStatus() {
    PowerStatus st;
    st.hasBattery = true;
    st.percent = static_cast<int>(gBattPct);
    st.voltageV = 3.30f + (static_cast<float>(gBattPct) / 100.0f) * 0.90f;
    st.chargeState = gCharging ? (gBattPct >= 100 ? CHARGE_FULL : CHARGE_CHARGING) : CHARGE_NONE;
    st.currentMa = gCharging ? 450 : -85;
    return st;
}
String PowerManager::formatBatteryText(const PowerStatus &st) const {
    char buf[36];
    const char *suf = (st.chargeState == CHARGE_CHARGING) ? " CHG" : ((st.chargeState == CHARGE_FULL) ? " FULL" : "");
    snprintf(buf, sizeof(buf), "%.2fV (%d%%)%s", st.voltageV, st.percent, suf);
    return String(buf);
}
bool PowerManager::readBattery(float &v, int &p) { PowerStatus s = readPowerStatus(); v = s.voltageV; p = s.percent; return true; }
float PowerManager::readBatteryVoltage() { return readPowerStatus().voltageV; }
int PowerManager::readBatteryPercent() { return readPowerStatus().percent; }
bool PowerManager::wasWokenByButton() const { return gWokeByButton; }
void PowerManager::enterDeepSleep() { applyFrontlightRaw(0, 0); gSleepState = 2; }
bool PowerManager::enterLightSleepForS3Wake() { gSleepState = 1; return true; }
String PowerManager::describeLauncherTarget() const { return "M5Launcher (Simulated)"; }
void PowerManager::rebootToLauncher() { applyFrontlightRaw(0, 0); gSleepState = 3; }

// DeviceIdentity emulator MACs
namespace DeviceIdentity {
String getWifiStaMac() { return "DE:AD:BE:EF:01:01"; }
String getWifiApMac() { return "DE:AD:BE:EF:01:02"; }
String getBleMac() { return "DE:AD:BE:EF:01:00"; }
void getBleStaticAddrLe(uint8_t out[6]) {
    const uint8_t b[6] = {0x00, 0x01, 0xEF, 0xBE, 0xAD, 0xDE};
    std::memcpy(out, b, 6);
}
String getMacSuffix() { return "0100"; }
String getBleDeviceName() { return String(BLE_DEVICE_NAME) + "-0100"; }
String getSoftApSsid() { return String(WIFI_AP_SSID) + "-0100"; }
}  // namespace DeviceIdentity

// BleManager transport stubs (protocol lives in src/io/ble_commands.cpp & ble_library_cmds.cpp)
BleManager::BleManager()
    : _running(false), _connected(false), _connChanged(false), _peerMtu(BLE_DEFAULT_MTU),
      _shouldExitBle(false), _needsPreview(false), _needsSettingsRefresh(false),
      _hasPendingCmd(false), _captureOut(nullptr) {}
bool BleManager::start() { _running = true; _connected = false; _connChanged = false; return true; }
void BleManager::stop() { _running = false; _connected = false; _connChanged = false; }
void BleManager::handle() {}
bool BleManager::consumeConnectionChanged() { const bool c = _connChanged; _connChanged = false; return c; }
void BleManager::appendRxBytes(const char *, size_t) {}
void BleManager::setConnectedState(bool connected) { _connected = connected; _connChanged = true; }
void BleManager::setPeerMtu(uint16_t mtu) { _peerMtu = mtu; }
void BleManager::sendResponse(const String &payload) {
    if (_captureOut) { *_captureOut = payload; return; }
    Serial.print("[BLE-TX] ");
    Serial.println(payload);
}

// BarcodeWebServer mock
BarcodeWebServer::BarcodeWebServer()
    : _server(HTTP_PORT), _running(false), _isStaMode(false), _portalBridgeAp(false),
      _shouldExitWifi(false), _needsPreview(false), _needsReconnect(false),
      _needsSettingsRefresh(false), _needsPortalUiRefresh(false), _lastClientMs(0) {}
void BarcodeWebServer::start() { startSoftApOnly(); }
void BarcodeWebServer::startSoftApOnly() {
    _running = true; _isStaMode = false; _portalBridgeAp = false;
    _activeSsid = DeviceIdentity::getSoftApSsid(); _activeIp = WIFI_PORTAL_IP;
    WiFi.setMockStatus(WL_DISCONNECTED);
}
bool BarcodeWebServer::startStaOnly(const String &preferredSsid, String &outFailedSsid) {
    String ssid = preferredSsid;
    if (ssid.length() == 0) {
        const auto nets = Storage.loadSavedWifiNetworks();
        if (!nets.empty()) ssid = nets[0].ssid;
    }
    if (ssid.length() == 0) { outFailedSsid = ""; return false; }
    _running = true; _isStaMode = true; _portalBridgeAp = false;
    _activeSsid = ssid; _activeIp = "192.168.1.42";
    WiFi.setMockStatus(WL_CONNECTED);
    PortalProbe.probe();
    return true;
}
bool BarcodeWebServer::startStaOrFallback() { String f; return startStaOnly("", f) ? true : (startSoftApOnly(), false); }
void BarcodeWebServer::stop() { _running = false; _isStaMode = false; _portalBridgeAp = false; WiFi.setMockStatus(WL_DISCONNECTED); }
void BarcodeWebServer::handle() {}
bool BarcodeWebServer::hasActiveClient() const { return false; }
int BarcodeWebServer::getApClientCount() const { return 0; }
bool BarcodeWebServer::retryCaptivePortalAutoAccept() { return false; }

// WifiPortalProbe mock
void WifiPortalProbe::reset() { _status = CaptivePortalStatus(); }
CaptivePortalStatus WifiPortalProbe::probe() {
    _status.checked = true; _status.detected = false; _status.httpCode = 204;
    _status.portalUrl = ""; _status.summary = "Simulated LAN OK";
    return _status;
}
bool WifiPortalProbe::tryAutoAccept(String &out) { out = "No portal detected"; return true; }
bool WifiPortalProbe::submitCustom(const String &, const String &, const String &, String &out) {
    out = "Simulated submit"; return true;
}

#endif  // PAPERCODE_EMULATOR
