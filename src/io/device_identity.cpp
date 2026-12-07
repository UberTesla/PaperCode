#include "device_identity.h"
#include "../config/app_config.h"
#include <esp_mac.h>

namespace {

String formatMacBytes(const uint8_t mac[6]) {
    char buf[18];
    snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return String(buf);
}

String formatMac(esp_mac_type_t type) {
    uint8_t mac[6] = {0};
    if (esp_read_mac(mac, type) != ESP_OK) {
        return "00:00:00:00:00:00";
    }
    return formatMacBytes(mac);
}

void deriveBleStaticMacMsb(uint8_t mac[6]) {
    if (esp_read_mac(mac, ESP_MAC_BT) != ESP_OK) {
        mac[0] = 0xC0; mac[1] = BLE_STATIC_ADDR_XOR_1; mac[2] = BLE_STATIC_ADDR_XOR_2;
        mac[3] = 0x00; mac[4] = 0x00; mac[5] = 0x01;
        return;
    }
    mac[0] |= 0xC0;
    mac[1] ^= BLE_STATIC_ADDR_XOR_1;
    mac[2] ^= BLE_STATIC_ADDR_XOR_2;
    const uint8_t lo0 = mac[0] & 0x3F;
    if (lo0 == 0 && mac[1] == 0 && mac[2] == 0 && mac[3] == 0 && mac[4] == 0 && mac[5] == 0) {
        mac[3] = 0x01;
    } else if (lo0 == 0x3F && mac[1] == 0xFF && mac[2] == 0xFF && mac[3] == 0xFF && mac[4] == 0xFF && mac[5] == 0xFF) {
        mac[3] = 0xFE;
    }
}

}  // namespace

namespace DeviceIdentity {

String getWifiStaMac() {
    return formatMac(ESP_MAC_WIFI_STA);
}

String getWifiApMac() {
    return formatMac(ESP_MAC_WIFI_SOFTAP);
}

String getBleMac() {
#if BLE_USE_STATIC_RANDOM_ADDR
    uint8_t mac[6] = {0};
    deriveBleStaticMacMsb(mac);
    return formatMacBytes(mac);
#else
    return formatMac(ESP_MAC_BT);
#endif
}

void getBleStaticAddrLe(uint8_t outAddrLe[6]) {
    uint8_t mac[6] = {0};
    deriveBleStaticMacMsb(mac);
    for (size_t i = 0; i < 6; i++) {
        outAddrLe[i] = mac[5 - i];
    }
}

String getMacSuffix() {
    uint8_t mac[6] = {0};
    if (esp_read_mac(mac, ESP_MAC_WIFI_STA) != ESP_OK) {
        return "0000";
    }
    char buf[5];
    snprintf(buf, sizeof(buf), "%02X%02X", mac[4], mac[5]);
    return String(buf);
}

String getBleDeviceName() {
#if APPEND_MAC_TO_IDENTIFIERS
    return String(BLE_DEVICE_NAME) + "-" + getMacSuffix();
#else
    return String(BLE_DEVICE_NAME);
#endif
}

String getSoftApSsid() {
#if APPEND_MAC_TO_IDENTIFIERS
    return String(WIFI_AP_SSID) + "-" + getMacSuffix();
#else
    return String(WIFI_AP_SSID);
#endif
}

}  // namespace DeviceIdentity
