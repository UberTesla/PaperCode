#include <Arduino.h>
#include "config/hardware_pins.h"
#include "config/app_config.h"
#include "core/queue_manager.h"
#include "storage/storage_adapter.h"
#include "io/power_manager.h"
#include "io/display_manager.h"
#include "io/touch_manager.h"
#include "io/web_server.h"
#include "io/ble_manager.h"

enum SyncMode {
    SYNC_OFF = 0,
    SYNC_WIFI,
    SYNC_BLE
};

static uint32_t lastActivityTime = 0;
static SyncMode syncMode = SYNC_OFF;

// S3 physical button (PCA9535 IO1_2) state machine
static bool s3Pressed = false;
static bool s3LongFired = false;
static bool s3PendingSingleClick = false;
static uint32_t s3PressStartMs = 0;
static uint32_t s3LastEdgeMs = 0;
static uint32_t s3LastReleaseMs = 0;

static void refreshActiveBarcode() {
    Display.showBarcode(
        Queue.getCurrent(),
        Queue.getActiveIndex(),
        Queue.count(),
        Queue.isSDCard()
    );
    lastActivityTime = millis();
}

static void showActiveWifiPortal() {
    if (WebManager.isStaMode()) {
        Display.showWifiLanPortal(
            WebManager.getConnectedSsid(),
            WebManager.getIpAddress(),
            WIFI_MDNS_HOST
        );
    } else {
        Display.showWifiPortal(WIFI_AP_SSID, WIFI_AP_PASS, WebManager.getIpAddress());
    }
}

static void enterWifiMode() {
    Serial.println("[MODE] Entering Wi-Fi Sync Mode");
    BleSync.stop();
    WebManager.stop();

    String savedSsid, savedPass;
    if (Storage.loadWifiCredentials(savedSsid, savedPass)) {
        Display.showMessage("Connecting Wi-Fi...", savedSsid);
    }

    syncMode = SYNC_WIFI;
    WebManager.start();
    showActiveWifiPortal();
    lastActivityTime = millis();
}

static void enterBleMode() {
    Serial.println("[MODE] Entering BLE Sync Mode");
    WebManager.stop();
    BleSync.stop();

    syncMode = SYNC_BLE;
    BleSync.start();
    Display.showBlePortal(BLE_DEVICE_NAME, BleSync.isConnected(), BLE_COMPANION_URL);
    lastActivityTime = millis();
}

static void exitSyncMode() {
    if (syncMode == SYNC_OFF) return;
    Serial.println("[MODE] Exiting Sync Mode");
    WebManager.stop();
    BleSync.stop();
    syncMode = SYNC_OFF;
    refreshActiveBarcode();
}

static void toggleSyncRadio() {
    if (syncMode == SYNC_WIFI) enterBleMode();
    else enterWifiMode();
}

static void handleS3SingleClick() {
    Serial.println("[BTN] S3 single click");
    if (syncMode != SYNC_OFF) {
        exitSyncMode();
        return;
    }
    Queue.next();
    refreshActiveBarcode();
}

static void handleS3DoubleClick() {
    Serial.println("[BTN] S3 double-click -> Switch Sync Mode");
    toggleSyncRadio();
}

static void handleS3LongPress() {
    Serial.println("[BTN] S3 long press -> Returning to M5Launcher...");
    WebManager.stop();
    BleSync.stop();
    Display.showMessage("Rebooting...", "Returning to M5Launcher");
    delay(REBOOT_NOTICE_MS);
    ESP.restart();
}

static void pollExpanderButtonS3() {
    const uint32_t now = millis();
    const bool rawPressed = Display.readExpanderButtonS3();

    if (rawPressed != s3Pressed && (now - s3LastEdgeMs) >= BTN_DEBOUNCE_MS) {
        s3Pressed = rawPressed;
        s3LastEdgeMs = now;

        if (s3Pressed) {
            s3PressStartMs = now;
            s3LongFired = false;
        } else if (!s3LongFired) {
            if (s3PendingSingleClick && (now - s3LastReleaseMs) <= DOUBLE_CLICK_MS) {
                s3PendingSingleClick = false;
                handleS3DoubleClick();
            } else {
                s3PendingSingleClick = true;
                s3LastReleaseMs = now;
            }
        }
    }

    if (s3Pressed && !s3LongFired && (now - s3PressStartMs) >= LONG_PRESS_MS) {
        s3LongFired = true;
        s3PendingSingleClick = false;
        handleS3LongPress();
    }

    if (s3PendingSingleClick && !s3Pressed && (now - s3LastReleaseMs) > DOUBLE_CLICK_MS) {
        s3PendingSingleClick = false;
        handleS3SingleClick();
    }
}

static void handleTouchAction(TouchAction action) {
    if (action == TOUCH_NONE) return;
    lastActivityTime = millis();

    if (action == TOUCH_PREV) {
        if (syncMode != SYNC_OFF) {
            exitSyncMode();
            return;
        }
        Queue.prev();
        refreshActiveBarcode();
    } else if (action == TOUCH_NEXT) {
        if (syncMode != SYNC_OFF) {
            exitSyncMode();
            return;
        }
        Queue.next();
        refreshActiveBarcode();
    } else if (action == TOUCH_MENU) {
        toggleSyncRadio();
    }
}

void setup() {
    Serial.begin(115200);
    delay(300);

    Serial.println("\n=======================================================");
    Serial.println("  LilyGO T5-4.7 E-Paper S3 Pro Barcode Launcher");
    Serial.println("=======================================================");

    Power.begin();
    Display.begin();

    float battV = 0.0f;
    int battPct = 0;
    if (Power.readBattery(battV, battPct)) {
        Serial.printf("[POWER] BQ27220 Battery: %.2fV (%d%%)\n", battV, battPct);
    } else {
        Serial.println("[POWER] BQ27220 not detected / USB power");
    }

    Storage.begin();
    Queue.begin();
    Touch.begin();

    if (Power.wasWokenByButton()) {
        Serial.println("[WAKEUP] Button wake detected -> advancing queue");
        Queue.next();
    }

    refreshActiveBarcode();
    lastActivityTime = millis();
}

void loop() {
    pollExpanderButtonS3();
    handleTouchAction(Touch.pollAction());

    if (syncMode == SYNC_WIFI) {
        WebManager.handle();
        lastActivityTime = millis();

        if (WebManager.shouldPreview()) {
            WebManager.clearPreviewFlag();
            Serial.println("[WIFI] Live previewing selected barcode");
            refreshActiveBarcode();
        }
        if (WebManager.shouldReconnectWifi()) {
            WebManager.clearReconnectFlag();
            enterWifiMode();
        }
        if (WebManager.shouldExitWifi()) {
            WebManager.clearExitFlag();
            exitSyncMode();
        }
    } else if (syncMode == SYNC_BLE) {
        BleSync.handle();
        lastActivityTime = millis();

        if (BleSync.consumeConnectionChanged()) {
            Display.showBlePortal(BLE_DEVICE_NAME, BleSync.isConnected(), BLE_COMPANION_URL);
        }
        if (BleSync.shouldPreview()) {
            BleSync.clearPreviewFlag();
            Serial.println("[BLE] Live previewing selected barcode");
            refreshActiveBarcode();
        }
        if (BleSync.shouldExitBle()) {
            BleSync.clearExitFlag();
            exitSyncMode();
        }
    } else if (millis() - lastActivityTime > INACTIVITY_TIMEOUT_MS) {
        Display.showSleepBadge();
        Display.powerOff();
        Power.enterDeepSleep();
    }

    delay(LOOP_POLL_DELAY_MS);
}
