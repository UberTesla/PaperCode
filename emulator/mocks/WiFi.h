#pragma once

#include <Arduino.h>
#include <vector>

enum {
    WL_DISCONNECTED = 0,
    WL_CONNECTED = 3
};

enum {
    WIFI_OFF = 0,
    WIFI_STA = 1,
    WIFI_AP = 2,
    WIFI_AP_STA = 3
};

enum {
    WIFI_AUTH_OPEN = 0,
    WIFI_AUTH_WPA2_PSK = 3
};

struct EmuMockAp {
    const char *ssid;
    int rssi;
    int encType;
};

class WiFiClass {
public:
    void mode(int) {}
    void disconnect(bool = false) {}

    int status() const { return _status; }
    void setMockStatus(int st) { _status = st; }

    int scanNetworks(bool = false, bool = false) {
        _lastScanCount = 3;
        return _lastScanCount;
    }

    String SSID(int i) const {
        static const EmuMockAp kAps[3] = {
            {"PaperCode-Lab", -48, WIFI_AUTH_WPA2_PSK},
            {"Guest-WiFi", -67, WIFI_AUTH_OPEN},
            {"Workshop-2G", -74, WIFI_AUTH_WPA2_PSK}
        };
        if (i < 0 || i >= 3) return String("");
        return String(kAps[i].ssid);
    }

    int RSSI(int i) const {
        static const int kRssi[3] = {-48, -67, -74};
        return (i >= 0 && i < 3) ? kRssi[i] : -100;
    }

    int encryptionType(int i) const {
        static const int kEnc[3] = {WIFI_AUTH_WPA2_PSK, WIFI_AUTH_OPEN, WIFI_AUTH_WPA2_PSK};
        return (i >= 0 && i < 3) ? kEnc[i] : WIFI_AUTH_WPA2_PSK;
    }

    void scanDelete() { _lastScanCount = 0; }

private:
    int _status = WL_DISCONNECTED;
    int _lastScanCount = 0;
};

extern WiFiClass WiFi;
