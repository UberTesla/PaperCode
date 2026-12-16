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
#include "io/editor_controller.h"
#include "io/keyboard_controller.h"
#include "io/wifi_picker_controller.h"
#include "io/device_identity.h"
#include "io/web_server.h"
#include "io/ble_manager.h"
#include "io/usb_serial_bridge.h"
#include "io/wifi_portal_probe.h"
#include "io/status_context.h"

enum ActiveView { VIEW_BARCODE = 0, VIEW_PORTAL, VIEW_BROWSER, VIEW_EDITOR, VIEW_KEYBOARD, VIEW_WIFI_PICKER };
enum KeyboardOwner { KB_OWNER_EDITOR = 0, KB_OWNER_WIFI_PICKER };

static void applyPowerSettingsFromStorage();
static void syncSettingsFromStorage();

static uint32_t lastActivityTime = 0, lastInputActivityTime = 0, lastPowerPollTime = 0;
static SyncMode syncMode = SYNC_OFF;
static ActiveView activeView = VIEW_BARCODE;
static KeyboardOwner kbOwner = KB_OWNER_EDITOR;
static bool sleepEnabled = true, autoDimEnabled = DEFAULT_AUTO_DIM_EN, s3WakeEnabled = false;
static bool lastWifiClientActive = false, lastUsbActive = false;
static bool bootWasPressed = false;
static uint32_t bootLastEdgeMs = 0;
static PowerStatus lastShownPower = {false, 0.0f, 0, CHARGE_NONE, 0};

static bool pollBootPress() {
    const bool pressed = (digitalRead(PIN_BTN_BOOT) == LOW);
    const uint32_t now = millis();
    if (pressed != bootWasPressed && (now - bootLastEdgeMs) >= BTN_DEBOUNCE_MS) {
        bootWasPressed = pressed;
        bootLastEdgeMs = now;
        return pressed;
    }
    return false;
}

static StatusBarContext buildStatusBarCtx(bool sleeping) {
    return buildStatusBarContext(syncMode, sleepEnabled, sleeping);
}

static void refreshActiveBarcode() {
    StatusBarContext ctx = buildStatusBarCtx(false);
    lastShownPower = ctx.power;
    activeView = VIEW_BARCODE;
    Display.showBarcode(Queue.getCurrent(), ctx);
    lastActivityTime = millis();
}

static void refreshBrowser() {
    activeView = VIEW_BROWSER;
    Display.showBrowser(Browser.buildViewState(sleepEnabled, autoDimEnabled, s3WakeEnabled));
    lastActivityTime = millis();
}

static void refreshEditor() {
    activeView = VIEW_EDITOR;
    Display.showEditor(Editor.buildViewState());
    lastActivityTime = millis();
}

static void refreshWifiPicker() {
    activeView = VIEW_WIFI_PICKER;
    Display.showWifiPicker(WifiPicker.buildViewState());
    lastActivityTime = millis();
}

static void showActiveWifiPortal() {
    activeView = VIEW_PORTAL;
    lastWifiClientActive = WebManager.hasActiveClient();
    if (WebManager.isStaMode() && WebManager.isPortalBridgeAp()) {
        Display.showWifiPortalBridge(WebManager.getConnectedSsid(), DeviceIdentity::getWifiStaMac(),
                                     DeviceIdentity::getSoftApSsid(), WIFI_AP_PASS, WIFI_PORTAL_IP,
                                     PortalProbe.getStatus().summary);
    } else if (WebManager.isStaMode()) {
        Display.showWifiLanPortal(WebManager.getConnectedSsid(), WebManager.getIpAddress(),
                                  WIFI_MDNS_HOST, DeviceIdentity::getWifiStaMac(), PortalProbe.getStatus().portalUrl);
    } else {
        Display.showWifiPortal(DeviceIdentity::getSoftApSsid(), WIFI_AP_PASS, WebManager.getIpAddress(),
                               DeviceIdentity::getWifiApMac(), WebManager.getApClientCount(), Storage.hasSavedWifiNetworks());
    }
}

static void enterBleMode() {
    WebManager.stop();
    BleSync.stop();
    syncMode = SYNC_BLE;
    BleSync.start();
    activeView = VIEW_PORTAL;
    Display.showBlePortal(DeviceIdentity::getBleDeviceName(), DeviceIdentity::getBleMac(),
                          BleSync.isConnected(), BLE_COMPANION_URL);
    lastActivityTime = millis();
}

static void enterWifiApMode() {
    BleSync.stop();
    syncMode = SYNC_WIFI_AP;
    WebManager.startSoftApOnly();
    showActiveWifiPortal();
    lastActivityTime = millis();
}

static void enterWifiLanMode(const String &preferredSsid = "") {
    BleSync.stop();
    const auto nets = Storage.loadSavedWifiNetworks();
    if (preferredSsid.length() > 0) {
        Display.showMessage("Connecting Wi-Fi...", preferredSsid);
    } else if (!nets.empty()) {
        Display.showMessage("Connecting Wi-Fi...",
                            nets.size() > 1 ? ("Scanning " + String(nets.size()) + " saved") : nets[0].ssid);
    }
    String failedSsid;
    if (WebManager.startStaOnly(preferredSsid, failedSsid)) {
        syncMode = SYNC_WIFI_STA;
        showActiveWifiPortal();
    } else {
        syncMode = SYNC_OFF;
        WifiPicker.open(failedSsid);
        refreshWifiPicker();
    }
    lastActivityTime = millis();
}

static void exitSyncMode() {
    if (syncMode == SYNC_OFF) return;
    WebManager.stop();
    BleSync.stop();
    syncMode = SYNC_OFF;
    refreshActiveBarcode();
}

static void leavePortalOrExitSync() {
    if (syncMode == SYNC_OFF) return;
    if (Queue.count() == 0) refreshActiveBarcode();
    else exitSyncMode();
}

static void cycleSyncMode() {
    if (syncMode == SYNC_OFF || syncMode == SYNC_WIFI_STA) { enterBleMode(); return; }
    if (syncMode == SYNC_BLE) { enterWifiApMode(); return; }
    if (Storage.hasSavedWifiNetworks()) enterWifiLanMode();
    else enterBleMode();
}

static void rebootToLauncher() {
    WebManager.stop(); BleSync.stop();
    Display.showMessage("Rebooting to M5Launcher", Power.describeLauncherTarget());
    delay(REBOOT_NOTICE_MS);
    Display.powerOff();
    Power.rebootToLauncher();
}

static void performSleep() {
    if (activeView != VIEW_BARCODE) Display.showBarcode(Queue.getCurrent(), buildStatusBarCtx(true));
    else Display.showSleepBadge(buildStatusBarCtx(true));
    delay(SLEEP_BADGE_HOLD_MS);

    if (s3WakeEnabled) {
        Display.powerSleepLight();
        delay(80);
        Display.clearExpanderInterrupt();
        Power.enterLightSleepForS3Wake();
        const uint32_t waitStart = millis();
        while ((Display.readExpanderButtonS3() || digitalRead(PIN_BTN_BOOT) == LOW) &&
               (millis() - waitStart) < 1500) {
            delay(10);
        }
        delay(40);
        Display.clearExpanderInterrupt();
        bootWasPressed = (digitalRead(PIN_BTN_BOOT) == LOW);
        bootLastEdgeMs = millis();
        lastInputActivityTime = millis();
        Queue.next();
        refreshActiveBarcode();
        return;
    }
    Display.powerOff();
    Power.enterDeepSleep();
}

static void handleButtonEvent(ButtonEvent ev) {
    if (ev == BTN_NONE) return;
    lastActivityTime = millis();
    lastInputActivityTime = millis();
    Power.wakeAutoDim();
    if (ev == BTN_SINGLE_CLICK) {
        if (activeView != VIEW_BARCODE && activeView != VIEW_PORTAL) { refreshActiveBarcode(); return; }
        if (syncMode != SYNC_OFF) { leavePortalOrExitSync(); return; }
        Queue.next();
        refreshActiveBarcode();
    } else if (ev == BTN_DOUBLE_CLICK) {
        cycleSyncMode();
    } else if (ev == BTN_LONG_PRESS) {
        rebootToLauncher();
    }
}

static void handleTouchInput() {
    int16_t px = 0, py = 0;
    if (!Touch.pollTap(px, py)) return;
    lastActivityTime = millis();
    lastInputActivityTime = millis();
    const bool wokeAutoDim = Power.wakeAutoDim();

    if (activeView == VIEW_KEYBOARD) {
        KeyboardResult res = Keyboard.handleTap(px, py);
        if (res == KB_STAY) { Display.showKeyboard(Keyboard.buildViewState()); return; }
        if (kbOwner == KB_OWNER_WIFI_PICKER) {
            if (res == KB_SAVE) {
                WifiPickerResult wres = WifiPicker.applyKeyboardValue(Keyboard.getText());
                if (wres == WP_OPEN_KEYBOARD) {
                    Keyboard.open(WifiPicker.getKeyboardPrompt(), WifiPicker.getKeyboardInitialValue(),
                                  WifiPicker.getKeyboardMaxLen());
                    Display.showKeyboard(Keyboard.buildViewState());
                    return;
                }
                if (wres == WP_CONNECT_SSID) {
                    enterWifiLanMode(WifiPicker.getSelectedSsid());
                    return;
                }
            } else {
                WifiPicker.cancelKeyboard();
            }
            refreshWifiPicker();
            return;
        }
        if (res == KB_SAVE) Editor.applyKeyboardValue(Keyboard.getText());
        refreshEditor();
        return;
    }
    if (activeView == VIEW_EDITOR) {
        EditorResult res = Editor.handleTap(px, py);
        if (res == ED_NONE) return;
        if (res == ED_STAY) refreshEditor();
        else if (res == ED_OPEN_KEYBOARD) {
            kbOwner = KB_OWNER_EDITOR;
            Keyboard.open(Editor.getKeyboardPrompt(), Editor.getKeyboardInitialValue(), Editor.getKeyboardMaxLen());
            activeView = VIEW_KEYBOARD;
            Display.showKeyboard(Keyboard.buildViewState());
        } else refreshBrowser();
        return;
    }
    if (activeView == VIEW_WIFI_PICKER) {
        WifiPickerResult res = WifiPicker.handleTap(px, py);
        if (res == WP_NONE) return;
        if (res == WP_STAY) refreshWifiPicker();
        else if (res == WP_CONNECT_SSID) enterWifiLanMode(WifiPicker.getSelectedSsid());
        else if (res == WP_SCAN_NEARBY) {
            Display.showMessage("Scanning Wi-Fi...", "Searching nearby networks");
            WifiPicker.runScan();
            refreshWifiPicker();
        } else if (res == WP_OPEN_KEYBOARD) {
            kbOwner = KB_OWNER_WIFI_PICKER;
            Keyboard.open(WifiPicker.getKeyboardPrompt(), WifiPicker.getKeyboardInitialValue(),
                          WifiPicker.getKeyboardMaxLen());
            activeView = VIEW_KEYBOARD;
            Display.showKeyboard(Keyboard.buildViewState());
        } else if (res == WP_FALLBACK_AP) enterWifiApMode();
        else refreshActiveBarcode();
        return;
    }
    if (activeView == VIEW_BROWSER) {
        BrowserResult res = Browser.handleTap(px, py, sleepEnabled, autoDimEnabled, s3WakeEnabled, wokeAutoDim);
        if (res == BR_NONE) return;
        if (res == BR_STAY) refreshBrowser();
        else if (res == BR_SETTINGS_RESTORED) { syncSettingsFromStorage(); refreshBrowser(); }
        else if (res == BR_CLOSE_SHOW_BARCODE) refreshActiveBarcode();
        else if (res == BR_NEW_BARCODE) { Editor.openNewBarcode(); refreshEditor(); }
        else if (res == BR_EDIT_BARCODE) { Editor.openEditBarcode(Browser.getTargetId()); refreshEditor(); }
        else if (res == BR_NEW_PLAYLIST) { Editor.openNewPlaylist(); refreshEditor(); }
        else if (res == BR_EDIT_PLAYLIST) { Editor.openEditPlaylist(Browser.getTargetId()); refreshEditor(); }
        else if (res == BR_ENTER_BLE) enterBleMode();
        else if (res == BR_ENTER_AP) enterWifiApMode();
        else if (res == BR_ENTER_LAN) enterWifiLanMode();
        else if (res == BR_OPEN_WIFI_PICKER) { WifiPicker.open(""); refreshWifiPicker(); }
        else if (res == BR_REBOOT) rebootToLauncher();
        return;
    }

    const TouchAction action = (activeView == VIEW_PORTAL) ? Touch.mapPortalTap(px, py) : Touch.mapBarcodeTap(px, py);
    if (action == TOUCH_PREV || action == TOUCH_NEXT) {
        if (syncMode != SYNC_OFF) { leavePortalOrExitSync(); return; }
        if (Queue.count() <= 1) return;
        if (action == TOUCH_PREV) Queue.prev(); else Queue.next();
        refreshActiveBarcode();
    } else if (action == TOUCH_MENU) {
        if (activeView == VIEW_PORTAL && syncMode == SYNC_WIFI_STA && WebManager.isPortalBridgeAp()) {
            Display.showMessage("Retrying Portal...", "Checking captive portal access");
            WebManager.retryCaptivePortalAutoAccept();
            showActiveWifiPortal();
            return;
        }
        cycleSyncMode();
    } else if (action == TOUCH_LIBRARY) {
        Browser.open(TAB_LIBRARY);
        refreshBrowser();
    } else if (action == TOUCH_LIGHT) {
        if (wokeAutoDim) return;
        Storage.saveLightSlot(Power.cycleLightSlot());
        Storage.saveFrontlight(Power.getFrontlight());
        if (activeView == VIEW_BARCODE) refreshActiveBarcode();
    } else if (action == TOUCH_SLEEP) {
        sleepEnabled = !sleepEnabled;
        Storage.saveSleepEnabled(sleepEnabled);
        if (activeView == VIEW_BARCODE) refreshActiveBarcode();
    } else if (action == TOUCH_SLEEP_NOW) {
        if (syncMode != SYNC_OFF) { WebManager.stop(); BleSync.stop(); syncMode = SYNC_OFF; }
        performSleep();
    } else if ((action == TOUCH_COUNT_DEC || action == TOUCH_COUNT_INC) && activeView == VIEW_BARCODE && Queue.count() > 0) {
        Queue.adjustCurrentCount(action == TOUCH_COUNT_DEC ? -1 : 1);
        refreshActiveBarcode();
    }
}

static void applyPowerSettingsFromStorage() {
    uint8_t presets[LIGHT_PRESET_COUNT];
    Storage.loadLightPresets(presets);
    Power.setLightPresets(presets);
    const uint8_t savedSlot = Storage.loadLightSlot(), savedPwm = Storage.loadFrontlight();
    if (savedPwm == 0) Power.selectLightSlot(0);
    else if (savedSlot >= 1 && savedSlot <= LIGHT_PRESET_COUNT) {
        Power.selectLightSlot(savedSlot);
        if (Power.getFrontlight() != savedPwm) Power.setFrontlight(savedPwm);
    } else Power.setFrontlight(savedPwm);
}

static void syncSettingsFromStorage() {
    sleepEnabled = Storage.loadSleepEnabled();
    autoDimEnabled = Storage.loadAutoDimEnabled();
    s3WakeEnabled = Storage.loadS3WakeEnabled();
    applyPowerSettingsFromStorage();
    lastInputActivityTime = millis();
    Power.wakeAutoDim();
    if (activeView == VIEW_BARCODE) refreshActiveBarcode();
}

void setup() {
    Serial.begin(115200);
    delay(300);
    Power.begin();
    pinMode(PIN_BTN_BOOT, INPUT_PULLUP);
    Display.begin(); Storage.begin();
    sleepEnabled = Storage.loadSleepEnabled();
    autoDimEnabled = Storage.loadAutoDimEnabled();
    s3WakeEnabled = Storage.loadS3WakeEnabled();
    applyPowerSettingsFromStorage();

    Queue.begin(); Touch.begin();
    if (Power.wasWokenByButton()) {
        Queue.next();
        const uint32_t waitStart = millis();
        while (digitalRead(PIN_BTN_BOOT) == LOW && (millis() - waitStart) < 1500) delay(10);
    }
    bootWasPressed = (digitalRead(PIN_BTN_BOOT) == LOW);
    bootLastEdgeMs = millis();
    refreshActiveBarcode();
    lastActivityTime = millis(); lastInputActivityTime = millis(); lastPowerPollTime = millis();
}

void loop() {
    handleButtonEvent(S3Button.poll(Display.readExpanderButtonS3()));
    if (pollBootPress()) handleButtonEvent(BTN_SINGLE_CLICK);
    handleTouchInput();
    UsbBridge.handle();
    if (UsbBridge.shouldPreview()) { UsbBridge.clearPreviewFlag(); lastInputActivityTime = millis(); Power.wakeAutoDim(); refreshActiveBarcode(); }
    if (UsbBridge.shouldRefreshSettings()) { UsbBridge.clearSettingsRefreshFlag(); syncSettingsFromStorage(); }
    const bool usbNow = UsbBridge.hasActiveClient();
    if (usbNow != lastUsbActive) { lastUsbActive = usbNow; if (activeView == VIEW_BARCODE) refreshActiveBarcode(); }

    if (syncMode == SYNC_WIFI_AP || syncMode == SYNC_WIFI_STA) {
        WebManager.handle();
        lastActivityTime = millis();
        const bool clientNow = WebManager.hasActiveClient();
        if (clientNow != lastWifiClientActive) {
            lastWifiClientActive = clientNow;
            if (activeView == VIEW_BARCODE) refreshActiveBarcode();
            else if (!WebManager.isStaMode()) showActiveWifiPortal();
        }
        if (WebManager.shouldPreview()) { WebManager.clearPreviewFlag(); lastInputActivityTime = millis(); Power.wakeAutoDim(); refreshActiveBarcode(); }
        if (WebManager.shouldRefreshSettings()) { WebManager.clearSettingsRefreshFlag(); syncSettingsFromStorage(); }
        if (WebManager.shouldRefreshPortalUi()) {
            WebManager.clearPortalUiRefreshFlag();
            if (activeView == VIEW_PORTAL) showActiveWifiPortal();
            else if (activeView == VIEW_BARCODE) refreshActiveBarcode();
        }
        if (WebManager.shouldReconnectWifi()) { WebManager.clearReconnectFlag(); enterWifiLanMode(); }
        if (WebManager.shouldExitWifi()) { WebManager.clearExitFlag(); exitSyncMode(); }
    } else if (syncMode == SYNC_BLE) {
        BleSync.handle();
        lastActivityTime = millis();
        if (BleSync.consumeConnectionChanged()) {
            if (activeView == VIEW_BARCODE) refreshActiveBarcode();
            else Display.showBlePortal(DeviceIdentity::getBleDeviceName(), DeviceIdentity::getBleMac(),
                                       BleSync.isConnected(), BLE_COMPANION_URL);
        }
        if (BleSync.shouldPreview()) { BleSync.clearPreviewFlag(); lastInputActivityTime = millis(); Power.wakeAutoDim(); refreshActiveBarcode(); }
        if (BleSync.shouldRefreshSettings()) { BleSync.clearSettingsRefreshFlag(); syncSettingsFromStorage(); }
        if (BleSync.shouldExitBle()) { BleSync.clearExitFlag(); exitSyncMode(); }
    } else if (sleepEnabled && (millis() - lastActivityTime > INACTIVITY_TIMEOUT_MS)) {
        performSleep();
    }

    if (activeView == VIEW_BARCODE && (millis() - lastPowerPollTime) >= POWER_POLL_INTERVAL_MS) {
        lastPowerPollTime = millis();
        PowerStatus nowPower = Power.readPowerStatus();
        if (nowPower.chargeState != lastShownPower.chargeState || abs(nowPower.percent - lastShownPower.percent) >= BATT_REFRESH_DELTA_PCT) {
            refreshActiveBarcode();
        }
    }
    Power.updateAutoDim(autoDimEnabled, millis() - lastInputActivityTime);
    delay(LOOP_POLL_DELAY_MS);
}
