#include "device_identity.h"
#include "../config/app_config.h"
#include <esp_mac.h>

namespace {

String formatMac(esp_mac_type_t type) {
    uint8_t mac[6] = {0};
    if (esp_read_mac(mac, type) != ESP_OK) {
        return "00:00:00:00:00:00";
    }
    char buf[18];
    snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    return String(buf);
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
    return formatMac(ESP_MAC_BT);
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
