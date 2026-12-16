#pragma once

#include <Arduino.h>

#define APP_VERSION              "0.4.0"

// Barcode & Editor Limits
#define QR_MAX_VERSION           10
#define QR_MAX_PAYLOAD_BYTES     271
#define EDITOR_CODE_MAX_LEN      120
#define EDITOR_TEXT_MAX_LEN      48

// Wi-Fi Access Point & Captive Portal
#define WIFI_AP_SSID             "PaperCode"
#define WIFI_AP_PASS             "12345678"
#define WIFI_AP_CHANNEL          1
#define WIFI_PORTAL_IP           "192.168.4.1"
#define WIFI_AP_SUBNET_MASK      "255.255.255.0"
#define DNS_PORT                 53
#define HTTP_PORT                80

// Existing Wi-Fi (STA) + mDNS + Captive Portal Probe
#define WIFI_MDNS_HOST           "papercode"
#define WIFI_STA_TIMEOUT_MS      10000UL
#define WIFI_SCAN_MAX_RESULTS    15
#define WIFI_MAX_SAVED_NETWORKS  8
#define WIFI_CLIENT_ACTIVE_MS    60000UL
#define PORTAL_PROBE_HOST        "connectivitycheck.gstatic.com"
#define PORTAL_PROBE_PATH        "/generate_204"
#define PORTAL_PROBE_TIMEOUT_MS  3000UL
#define PORTAL_MAX_BODY_BYTES    4096
#define PORTAL_MAX_REDIRECTS     3

// USB CDC Serial Companion Bridge
#define USB_CMD_PREFIX           "PC:"
#define USB_MAX_RX_BYTES         24576
#define USB_CLIENT_ACTIVE_MS     60000UL

// Device Identifiers
#define APPEND_MAC_TO_IDENTIFIERS 1

// Bluetooth Low Energy (NimBLE Nordic UART Service)
#define BLE_DEVICE_NAME            "PaperCode"
#define BLE_USE_STATIC_RANDOM_ADDR 1
#define BLE_STATIC_ADDR_XOR_1      0x50  // 'P'
#define BLE_STATIC_ADDR_XOR_2      0x43  // 'C'
#define BLE_NUS_SERVICE_UUID     "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_NUS_RX_UUID          "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_NUS_TX_UUID          "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_MAX_RX_BYTES         24576
#define BLE_TX_CHUNK_SIZE        180
#define BLE_MIN_CHUNK_SIZE       20
#define BLE_DEFAULT_MTU          256
#define BLE_ATT_HEADER_BYTES     3
#define BLE_ATT_DEFAULT_MTU      23
#define BLE_TX_CHUNK_DELAY_MS    20
#define BLE_TX_NOTIFY_RETRIES    5
#define BLE_ADV_MIN_INTERVAL     0x20  // 20ms
#define BLE_ADV_MAX_INTERVAL     0x40  // 40ms
#define BLE_CONN_MIN_INTERVAL    0x06  // 7.5ms
#define BLE_CONN_MAX_INTERVAL    0x12  // 22.5ms
#define BLE_COMPANION_URL        "https://ubertesla.github.io/PaperCode/"

// Storage & Preferences
#define STORAGE_QUEUE_FILE       "/barcodes.json"
#define STORAGE_SETTINGS_FILE    "/papercode_settings.json"
#define STORAGE_BACKUP_FILE      "/papercode_backup.json"
#define QUEUE_SCHEMA_VERSION     2
#define PREFS_NAMESPACE          "papercode"
#define PREFS_KEY_ACTIVE_IDX     "active_idx"
#define PREFS_KEY_STA_SSID       "sta_ssid"
#define PREFS_KEY_STA_PASS       "sta_pass"
#define PREFS_KEY_WIFI_LIST      "wifi_list"
#define PREFS_KEY_SLEEP_EN       "sleep_en"
#define PREFS_KEY_AUTO_DIM       "auto_dim"
#define DEFAULT_AUTO_DIM_EN      true
#define PREFS_KEY_S3_WAKE        "s3_wake"
#define PREFS_KEY_FRONTLIGHT     "frontlight"
#define PREFS_KEY_LIGHT_P1       "light_p1"
#define PREFS_KEY_LIGHT_P2       "light_p2"
#define PREFS_KEY_LIGHT_P3       "light_p3"
#define PREFS_KEY_LIGHT_SLOT     "light_slot"
#define PREFS_KEY_ACTIVE_PL      "active_pl"

// Power & Input Timing
#define INACTIVITY_TIMEOUT_MS    180000UL  // 3 minutes before sleep
#define AUTODIM_DIM_TIMEOUT_MS   30000UL   // 30s before dimming frontlight
#define AUTODIM_OFF_TIMEOUT_MS   60000UL   // 60s before turning frontlight off
#define POWER_POLL_INTERVAL_MS   10000UL
#define BATT_REFRESH_DELTA_PCT   5
#define SLEEP_BADGE_HOLD_MS      200
#define BTN_DEBOUNCE_MS          40
#define LONG_PRESS_MS            2000
#define DOUBLE_CLICK_MS          400
#define LOOP_POLL_DELAY_MS       5
#define REBOOT_NOTICE_MS         800
#define LAUNCHER_REBOOT_DEEP_SLEEP_US 250000ULL  // 250ms RTC timer wake -> RESET_REASON_CORE_DEEP_SLEEP

// Default Queue Seed Data (used when neither SD nor LittleFS has /barcodes.json)
struct DefaultBarcodeSeed {
    const char *id;
    const char *title;
    const char *code;
    const char *type;
    const char *notes;
};

static const DefaultBarcodeSeed DEFAULT_BARCODES[] = {
    {"1", "Costco Wholesale",    "111894235889",                              "code128", "Primary Member #11189"},
    {"2", "Anytime Fitness Gym", "98234105",                                  "code128", "Scan at front door turnstile"},
    {"3", "VIP Boarding Pass",   "FLIGHT-AA942-GATEB12",                      "code128", "Flight AA942 Seat 4A"},
    {"4", "Guest Wi-Fi Network", "WIFI:S:Home_Guest;T:WPA;P:Welcome2026;;",   "qr",      "Point phone camera to join Wi-Fi"},
    {"5", "PaperCode Repository","https://github.com/UberTesla/PaperCode",   "qr",     "PaperCode M5Launcher App"}
};
static const size_t DEFAULT_BARCODE_COUNT = sizeof(DEFAULT_BARCODES) / sizeof(DEFAULT_BARCODES[0]);
