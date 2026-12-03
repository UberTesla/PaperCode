#pragma once

#include <Arduino.h>

// Wi-Fi Access Point & Captive Portal
#define WIFI_AP_SSID          "T5-Barcode-Queue"
#define WIFI_AP_PASS          "12345678"
#define WIFI_AP_CHANNEL       1
#define WIFI_PORTAL_IP        "192.168.4.1"
#define WIFI_AP_SUBNET_MASK   "255.255.255.0"
#define DNS_PORT              53
#define HTTP_PORT             80

// Existing Wi-Fi (STA) + mDNS
#define WIFI_MDNS_HOST        "t5-barcodes"
#define WIFI_STA_TIMEOUT_MS   10000UL
#define WIFI_SCAN_MAX_RESULTS 15

// Bluetooth Low Energy (NimBLE Nordic UART Service)
#define BLE_DEVICE_NAME       "T5-Barcode-Queue"
#define BLE_NUS_SERVICE_UUID  "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_NUS_RX_UUID       "6E400002-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_NUS_TX_UUID       "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"
#define BLE_MAX_RX_BYTES      8192
#define BLE_TX_CHUNK_SIZE     180
#define BLE_TX_CHUNK_DELAY_MS 12
#define BLE_COMPANION_URL     "https://github.com/Dave/t5-barcode-launcher"

// Storage & Preferences
#define STORAGE_QUEUE_FILE    "/barcodes.json"
#define PREFS_NAMESPACE       "barcode_app"
#define PREFS_KEY_ACTIVE_IDX  "active_idx"
#define PREFS_KEY_STA_SSID    "sta_ssid"
#define PREFS_KEY_STA_PASS    "sta_pass"

// Power & Input Timing
#define INACTIVITY_TIMEOUT_MS 180000UL  // 3 minutes before deep sleep
#define BTN_DEBOUNCE_MS       40
#define LONG_PRESS_MS         2000
#define DOUBLE_CLICK_MS       400
#define LOOP_POLL_DELAY_MS    5
#define REBOOT_NOTICE_MS      800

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
    {"5", "Project Repository",  "https://github.com/Dave/t5-barcode-launcher","qr",     "M5Launcher T5 Barcode App"}
};
static const size_t DEFAULT_BARCODE_COUNT = sizeof(DEFAULT_BARCODES) / sizeof(DEFAULT_BARCODES[0]);
