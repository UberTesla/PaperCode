#include <Arduino.h>
#include "config/hardware_pins.h"
#include "config/app_config.h"
#include "core/queue_manager.h"
#include "storage/storage_adapter.h"
#include "io/power_manager.h"
#include "io/display_manager.h"
#include "io/touch_manager.h"
#include "io/button_manager.h"
#include "io/browser_controller.h"
#include "io/device_identity.h"
#include "io/web_server.h"
#include "io/ble_manager.h"

enum SyncMode { SYNC_OFF = 0, SYNC_WIFI, SYNC_BLE };

static uint32_t lastActivityTime = 0;
static uint32_t lastPowerPollTime = 0;
static SyncMode syncMode = SYNC_OFF;
static bool sleepEnabled = true;
static bool viewingBarcode = true;
static bool browserOpen = false;
static bool lastWifiClientActive = false;
static PowerStatus lastShownPower = {false, 0.0f, 0, CHARGE_NONE, 0};

static StatusBarContext buildStatusBarCtx(bool sleeping) {
    StatusBarContext ctx;
    ctx.index = static_cast<size_t>(max(0, Queue.getActiveIndex()));
    ctx.total = Queue.count();
    ctx.isSD = Queue.isSDCard();
    ctx.playlistName = Queue.getActivePlaylistName();
    ctx.frontlight = Power.getFrontlight();
    ctx.lightSlot = Power.getActiveLightSlot();
    ctx.sleepEnabled = sleepEnabled;
    ctx.sleeping = sleeping;
    ctx.power = Power.readPowerStatus();
    if (syncMode == SYNC_WIFI) {
        const bool active = WebManager.hasActiveClient();
        ctx.connBadge = WebManager.isStaMode() ? (active ? "WIFI:LAN CON" : "WIFI:LAN")
                                               : (active ? "WIFI:AP CON" : "WIFI:AP");
        ctx.connInverted = WebManager.isStaMode() || active;
    } else if (syncMode == SYNC_BLE) {
        ctx.connBadge = BleSync.isConnected() ? "BT:CONNECTED" : "BT:WAITING";
        ctx.connInverted = BleSync.isConnected();
    }
    return ctx;
}

static void refreshActiveBarcode() {
    StatusBarContext ctx = buildStatusBarCtx(false);
    lastShownPower = ctx.power;
    viewingBarcode = true;
    browserOpen = false;
    Display.showBarcode(Queue.getCurrent(), ctx);
    lastActivityTime = millis();
}

static void refreshBrowser() {
    browserOpen = true;
    viewingBarcode = false;
    Display.showBrowser(Browser.buildViewState(sleepEnabled));
    lastActivityTime = millis();
}

static void showActiveWifiPortal() {
    viewingBarcode = false;
    browserOpen = false;
    lastWifiClientActive = WebManager.hasActiveClient();
    if (WebManager.isStaMode()) {
        Display.showWifiLanPortal(WebManager.getConnectedSsid(), WebManager.getIpAddress(),
                                  WIFI_MDNS_HOST, DeviceIdentity::getWifiStaMac());
    } else {
        Display.showWifiPortal(DeviceIdentity::getSoftApSsid(), WIFI_AP_PASS, WebManager.getIpAddress(),
                               DeviceIdentity::getWifiApMac(), WebManager.getApClientCount());
    }
}

static void enterWifiMode() {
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
    WebManager.stop();
    BleSync.stop();
    syncMode = SYNC_BLE;
    viewingBarcode = false;
    browserOpen = false;
    BleSync.start();
    Display.showBlePortal(DeviceIdentity::getBleDeviceName(), DeviceIdentity::getBleMac(),
                          BleSync.isConnected(), BLE_COMPANION_URL);
    lastActivityTime = millis();
}

static void exitSyncMode() {
    if (syncMode == SYNC_OFF) return;
    WebManager.stop();
    BleSync.stop();
    syncMode = SYNC_OFF;
    refreshActiveBarcode();
}

static void rebootToLauncher() {
    WebManager.stop();
    BleSync.stop();
    Display.showMessage("Rebooting...", "Returning to M5Launcher");
    delay(REBOOT_NOTICE_MS);
    ESP.restart();
}

static void cycleFrontlightPreset() {
    const uint8_t nextSlot = Power.cycleLightSlot();
    Storage.saveLightSlot(nextSlot);
    Storage.saveFrontlight(Power.getFrontlight());
    if (viewingBarcode) refreshActiveBarcode();
}

static void handleButtonEvent(ButtonEvent ev) {
    if (ev == BTN_NONE) return;
    lastActivityTime = millis();
    if (ev == BTN_SINGLE_CLICK) {
        if (browserOpen) { refreshActiveBarcode(); return; }
        if (syncMode != SYNC_OFF) { exitSyncMode(); return; }
        Queue.next();
        refreshActiveBarcode();
    } else if (ev == BTN_DOUBLE_CLICK) {
        browserOpen = false;
        if (syncMode == SYNC_WIFI) enterBleMode();
        else enterWifiMode();
    } else if (ev == BTN_LONG_PRESS) {
        rebootToLauncher();
    }
}

static void handleTouchInput() {
    int16_t px = 0, py = 0;
    if (!Touch.pollTap(px, py)) return;
    lastActivityTime = millis();

    if (browserOpen) {
        BrowserResult res = Browser.handleTap(px, py, sleepEnabled);
        if (res == BR_STAY) refreshBrowser();
        else if (res == BR_CLOSE_SHOW_BARCODE) refreshActiveBarcode();
        else if (res == BR_ENTER_WIFI) enterWifiMode();
        else if (res == BR_ENTER_BLE) enterBleMode();
        else if (res == BR_REBOOT) rebootToLauncher();
        return;
    }

    const TouchAction action = Touch.mapBarcodeTap(px, py);
    if (action == TOUCH_PREV) {
        if (syncMode != SYNC_OFF) { exitSyncMode(); return; }
        Queue.prev();
        refreshActiveBarcode();
    } else if (action == TOUCH_NEXT) {
        if (syncMode != SYNC_OFF) { exitSyncMode(); return; }
        Queue.next();
        refreshActiveBarcode();
    } else if (action == TOUCH_MENU) {
        if (syncMode == SYNC_WIFI) enterBleMode();
        else enterWifiMode();
    } else if (action == TOUCH_LIBRARY) {
        if (syncMode != SYNC_OFF) { WebManager.stop(); BleSync.stop(); syncMode = SYNC_OFF; }
        Browser.open(TAB_LIBRARY);
        refreshBrowser();
    } else if (action == TOUCH_LIGHT) {
        cycleFrontlightPreset();
    } else if (action == TOUCH_SLEEP) {
        sleepEnabled = !sleepEnabled;
        Storage.saveSleepEnabled(sleepEnabled);
        if (viewingBarcode) refreshActiveBarcode();
    }
}

void setup() {
    Serial.begin(115200);
    delay(300);
    Power.begin();
    Display.begin();
    Storage.begin();

    sleepEnabled = Storage.loadSleepEnabled();
    uint8_t presets[LIGHT_PRESET_COUNT];
    Storage.loadLightPresets(presets);
    Power.setLightPresets(presets);

    const uint8_t savedSlot = Storage.loadLightSlot();
    const uint8_t savedPwm = Storage.loadFrontlight();
    if (savedPwm == 0) {
        Power.selectLightSlot(0);
    } else if (savedSlot >= 1 && savedSlot <= LIGHT_PRESET_COUNT) {
        Power.selectLightSlot(savedSlot);
        if (Power.getFrontlight() != savedPwm) {
            Power.setFrontlight(savedPwm);
        }
    } else {
        Power.setFrontlight(savedPwm);
    }
    Queue.begin();
    Touch.begin();

    if (Power.wasWokenByButton()) Queue.next();
    refreshActiveBarcode();
    lastActivityTime = millis();
    lastPowerPollTime = millis();
}

void loop() {
    handleButtonEvent(S3Button.poll(Display.readExpanderButtonS3()));
    handleTouchInput();

    if (syncMode == SYNC_WIFI) {
        WebManager.handle();
        lastActivityTime = millis();
        const bool clientNow = WebManager.hasActiveClient();
        if (clientNow != lastWifiClientActive) {
            lastWifiClientActive = clientNow;
            if (viewingBarcode) refreshActiveBarcode();
            else if (!WebManager.isStaMode()) showActiveWifiPortal();
        }
        if (WebManager.shouldPreview()) { WebManager.clearPreviewFlag(); refreshActiveBarcode(); }
        if (WebManager.shouldRefreshSettings()) {
            WebManager.clearSettingsRefreshFlag();
            sleepEnabled = Storage.loadSleepEnabled();
            if (viewingBarcode) refreshActiveBarcode();
        }
        if (WebManager.shouldReconnectWifi()) { WebManager.clearReconnectFlag(); enterWifiMode(); }
        if (WebManager.shouldExitWifi()) { WebManager.clearExitFlag(); exitSyncMode(); }
    } else if (syncMode == SYNC_BLE) {
        BleSync.handle();
        lastActivityTime = millis();
        if (BleSync.consumeConnectionChanged()) {
            if (viewingBarcode) refreshActiveBarcode();
            else Display.showBlePortal(DeviceIdentity::getBleDeviceName(), DeviceIdentity::getBleMac(),
                                       BleSync.isConnected(), BLE_COMPANION_URL);
        }
        if (BleSync.shouldPreview()) { BleSync.clearPreviewFlag(); refreshActiveBarcode(); }
        if (BleSync.shouldRefreshSettings()) {
            BleSync.clearSettingsRefreshFlag();
            sleepEnabled = Storage.loadSleepEnabled();
            if (viewingBarcode) refreshActiveBarcode();
        }
        if (BleSync.shouldExitBle()) { BleSync.clearExitFlag(); exitSyncMode(); }
    } else if (sleepEnabled && (millis() - lastActivityTime > INACTIVITY_TIMEOUT_MS)) {
        if (browserOpen) Display.showBarcode(Queue.getCurrent(), buildStatusBarCtx(true));
        else Display.showSleepBadge(buildStatusBarCtx(true));
        delay(SLEEP_BADGE_HOLD_MS);
        Display.powerOff();
        Power.enterDeepSleep();
    }

    if (viewingBarcode && (millis() - lastPowerPollTime) >= POWER_POLL_INTERVAL_MS) {
        lastPowerPollTime = millis();
        PowerStatus nowPower = Power.readPowerStatus();
        if (nowPower.chargeState != lastShownPower.chargeState ||
            abs(nowPower.percent - lastShownPower.percent) >= BATT_REFRESH_DELTA_PCT) {
            refreshActiveBarcode();
        }
    }
    delay(LOOP_POLL_DELAY_MS);
}
