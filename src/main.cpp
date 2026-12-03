#include <Arduino.h>
#include "config/hardware_pins.h"
#include "config/app_config.h"
#include "core/queue_manager.h"
#include "storage/storage_adapter.h"
#include "io/power_manager.h"
#include "io/display_manager.h"
#include "io/touch_manager.h"
#include "io/button_manager.h"
#include "io/device_identity.h"
#include "io/web_server.h"
#include "io/ble_manager.h"

enum SyncMode {
    SYNC_OFF = 0,
    SYNC_WIFI,
    SYNC_BLE
};

static uint32_t lastActivityTime = 0;
static uint32_t lastPowerPollTime = 0;
static SyncMode syncMode = SYNC_OFF;
static bool sleepEnabled = true;
static bool viewingBarcode = true;
static bool lastWifiClientActive = false;
static PowerStatus lastShownPower = {false, 0.0f, 0, CHARGE_NONE, 0};

static StatusBarContext buildStatusBarCtx(bool sleeping) {
    StatusBarContext ctx;
    ctx.index = static_cast<size_t>(max(0, Queue.getActiveIndex()));
    ctx.total = Queue.count();
    ctx.isSD = Queue.isSDCard();
    ctx.playlistName = Queue.getActivePlaylistName();
    ctx.frontlight = Power.getFrontlight();
    ctx.sleepEnabled = sleepEnabled;
    ctx.sleeping = sleeping;
    ctx.power = Power.readPowerStatus();

    if (syncMode == SYNC_WIFI) {
        const bool clientActive = WebManager.hasActiveClient();
        if (WebManager.isStaMode()) {
            ctx.connBadge = clientActive ? "WIFI:LAN CON" : "WIFI:LAN";
            ctx.connInverted = true;
        } else {
            ctx.connBadge = clientActive ? "WIFI:AP CON" : "WIFI:AP";
            ctx.connInverted = clientActive;
        }
    } else if (syncMode == SYNC_BLE) {
        const bool bleCon = BleSync.isConnected();
        ctx.connBadge = bleCon ? "BT:CONNECTED" : "BT:WAITING";
        ctx.connInverted = bleCon;
    } else {
        ctx.connBadge = "";
        ctx.connInverted = false;
    }
    return ctx;
}

static void refreshActiveBarcode() {
    StatusBarContext ctx = buildStatusBarCtx(false);
    lastShownPower = ctx.power;
    viewingBarcode = true;
    Display.showBarcode(Queue.getCurrent(), ctx);
    lastActivityTime = millis();
}

static void showActiveWifiPortal() {
    viewingBarcode = false;
    lastWifiClientActive = WebManager.hasActiveClient();
    if (WebManager.isStaMode()) {
        Display.showWifiLanPortal(
            WebManager.getConnectedSsid(),
            WebManager.getIpAddress(),
            WIFI_MDNS_HOST,
            DeviceIdentity::getWifiStaMac()
        );
    } else {
        Display.showWifiPortal(
            DeviceIdentity::getSoftApSsid(),
            WIFI_AP_PASS,
            WebManager.getIpAddress(),
            DeviceIdentity::getWifiApMac(),
            WebManager.getApClientCount()
        );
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
    viewingBarcode = false;
    BleSync.start();
    Display.showBlePortal(
        DeviceIdentity::getBleDeviceName(),
        DeviceIdentity::getBleMac(),
        BleSync.isConnected(),
        BLE_COMPANION_URL
    );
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

static void handleButtonEvent(ButtonEvent ev) {
    if (ev == BTN_NONE) return;
    lastActivityTime = millis();

    if (ev == BTN_SINGLE_CLICK) {
        Serial.println("[BTN] S3 single click");
        if (syncMode != SYNC_OFF) {
            exitSyncMode();
            return;
        }
        Queue.next();
        refreshActiveBarcode();
    } else if (ev == BTN_DOUBLE_CLICK) {
        Serial.println("[BTN] S3 double-click -> Switch Sync Mode");
        toggleSyncRadio();
    } else if (ev == BTN_LONG_PRESS) {
        Serial.println("[BTN] S3 long press -> Returning to M5Launcher...");
        WebManager.stop();
        BleSync.stop();
        Display.showMessage("Rebooting...", "Returning to M5Launcher");
        delay(REBOOT_NOTICE_MS);
        ESP.restart();
    }
}

static void handleTouchAction(TouchAction action) {
    if (action == TOUCH_NONE) return;
    lastActivityTime = millis();

    if (action == TOUCH_PREV) {
        if (syncMode != SYNC_OFF) { exitSyncMode(); return; }
        Queue.prev();
        refreshActiveBarcode();
    } else if (action == TOUCH_NEXT) {
        if (syncMode != SYNC_OFF) { exitSyncMode(); return; }
        Queue.next();
        refreshActiveBarcode();
    } else if (action == TOUCH_MENU) {
        toggleSyncRadio();
    } else if (action == TOUCH_LIGHT) {
        uint8_t nextLight = Power.cycleFrontlight();
        Storage.saveFrontlight(nextLight);
        Serial.printf("[LIGHT] Frontlight set to %u\n", static_cast<unsigned int>(nextLight));
        if (viewingBarcode) refreshActiveBarcode();
    } else if (action == TOUCH_SLEEP) {
        sleepEnabled = !sleepEnabled;
        Storage.saveSleepEnabled(sleepEnabled);
        Serial.printf("[POWER] Auto-sleep %s\n", sleepEnabled ? "ENABLED" : "DISABLED");
        if (viewingBarcode) refreshActiveBarcode();
    }
}

void setup() {
    Serial.begin(115200);
    delay(300);

    Serial.println("\n=======================================================");
    Serial.println("  PaperCode (LilyGO T5-4.7 E-Paper S3 Pro)");
    Serial.println("=======================================================");

    Power.begin();
    Display.begin();
    Storage.begin();

    sleepEnabled = Storage.loadSleepEnabled();
    const uint8_t savedLight = Storage.loadFrontlight();
    Power.setFrontlight(savedLight);

    PowerStatus ps = Power.readPowerStatus();
    Serial.printf("[POWER] %s | Sleep=%s | Light=%u\n",
                  Power.formatBatteryText(ps).c_str(),
                  sleepEnabled ? "ON" : "OFF",
                  static_cast<unsigned int>(savedLight));

    Queue.begin();
    Touch.begin();

    if (Power.wasWokenByButton()) {
        Serial.println("[WAKEUP] Button wake detected -> advancing queue");
        Queue.next();
    }

    refreshActiveBarcode();
    lastActivityTime = millis();
    lastPowerPollTime = millis();
}

void loop() {
    handleButtonEvent(S3Button.poll(Display.readExpanderButtonS3()));
    handleTouchAction(Touch.pollAction());

    if (syncMode == SYNC_WIFI) {
        WebManager.handle();
        lastActivityTime = millis();

        const bool clientNow = WebManager.hasActiveClient();
        if (clientNow != lastWifiClientActive) {
            lastWifiClientActive = clientNow;
            if (viewingBarcode) refreshActiveBarcode();
            else if (!WebManager.isStaMode()) showActiveWifiPortal();
        }
        if (WebManager.shouldPreview()) {
            WebManager.clearPreviewFlag();
            refreshActiveBarcode();
        }
        if (WebManager.shouldRefreshSettings()) {
            WebManager.clearSettingsRefreshFlag();
            sleepEnabled = Storage.loadSleepEnabled();
            if (viewingBarcode) refreshActiveBarcode();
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
            if (viewingBarcode) {
                refreshActiveBarcode();
            } else {
                Display.showBlePortal(
                    DeviceIdentity::getBleDeviceName(),
                    DeviceIdentity::getBleMac(),
                    BleSync.isConnected(),
                    BLE_COMPANION_URL
                );
            }
        }
        if (BleSync.shouldPreview()) {
            BleSync.clearPreviewFlag();
            refreshActiveBarcode();
        }
        if (BleSync.shouldRefreshSettings()) {
            BleSync.clearSettingsRefreshFlag();
            sleepEnabled = Storage.loadSleepEnabled();
            if (viewingBarcode) refreshActiveBarcode();
        }
        if (BleSync.shouldExitBle()) {
            BleSync.clearExitFlag();
            exitSyncMode();
        }
    } else if (sleepEnabled && (millis() - lastActivityTime > INACTIVITY_TIMEOUT_MS)) {
        Display.showSleepBadge(buildStatusBarCtx(true));
        delay(SLEEP_BADGE_HOLD_MS);
        Display.powerOff();
        Power.enterDeepSleep();
    }

    if (viewingBarcode && (millis() - lastPowerPollTime) >= POWER_POLL_INTERVAL_MS) {
        lastPowerPollTime = millis();
        PowerStatus nowPower = Power.readPowerStatus();
        const int pctDelta = abs(nowPower.percent - lastShownPower.percent);
        if (nowPower.chargeState != lastShownPower.chargeState || pctDelta >= BATT_REFRESH_DELTA_PCT) {
            refreshActiveBarcode();
        }
    }

    delay(LOOP_POLL_DELAY_MS);
}
