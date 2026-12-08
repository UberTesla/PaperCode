#include "status_context.h"
#include "device_identity.h"
#include "web_server.h"
#include "ble_manager.h"
#include "usb_serial_bridge.h"
#include "../config/app_config.h"
#include "../storage/storage_adapter.h"

static void fillManagementInfo(StatusBarContext &ctx, SyncMode mode) {
    ctx.mgmtQrPayload = "";
    if (mode == SYNC_WIFI_STA || mode == SYNC_WIFI_AP) {
        if (WebManager.isStaMode() && WebManager.isPortalBridgeAp()) {
            const String url = String("http://") + WIFI_PORTAL_IP;
            ctx.mgmtQrPayload = url;
            ctx.mgmtLine1 = "Portal Bridge AP '" + DeviceIdentity::getSoftApSsid() + "' (pass: " + WIFI_AP_PASS + ")";
            ctx.mgmtLine2 = "Open " + url + " -> Wi-Fi to accept portal";
        } else if (WebManager.isStaMode()) {
            const String url = "http://" + WebManager.getIpAddress();
            ctx.mgmtQrPayload = url;
            ctx.mgmtLine1 = "Scan to manage barcodes: " + url;
            ctx.mgmtLine2 = "or http://" + String(WIFI_MDNS_HOST) + ".local (desktop)";
        } else {
            const String url = "http://" + WebManager.getIpAddress();
            ctx.mgmtQrPayload = url;
            ctx.mgmtLine1 = "Join Wi-Fi '" + WebManager.getConnectedSsid() + "' (pass: " + WIFI_AP_PASS + ")";
            ctx.mgmtLine2 = "then scan or open " + url;
        }
    } else if (mode == SYNC_BLE) {
        ctx.mgmtQrPayload = BLE_COMPANION_URL;
        ctx.mgmtLine1 = "Open in Chrome, connect to " + DeviceIdentity::getBleDeviceName();
        ctx.mgmtLine2 = "BLE MAC: " + DeviceIdentity::getBleMac();
    } else {
        ctx.mgmtLine1 = "Double-click S3 or tap Sync";
        ctx.mgmtLine2 = "to start BLE, Offline AP, or Wi-Fi LAN";
    }
}

StatusBarContext buildStatusBarContext(SyncMode mode, bool sleepEnabled, bool sleeping) {
    StatusBarContext ctx;
    ctx.index = static_cast<size_t>(max(0, Queue.getActiveIndex()));
    ctx.total = Queue.count();
    ctx.isSD = Queue.isSDCard();
    ctx.storageLabel = Storage.storageLabel();
    ctx.playlistName = Queue.getActivePlaylistName();
    ctx.connInverted = false;
    ctx.frontlight = Power.getFrontlight();
    ctx.lightSlot = Power.getActiveLightSlot();
    ctx.sleepEnabled = sleepEnabled;
    ctx.sleeping = sleeping;
    ctx.power = Power.readPowerStatus();

    if (mode == SYNC_WIFI_STA || mode == SYNC_WIFI_AP) {
        const bool active = WebManager.hasActiveClient();
        if (WebManager.isStaMode() && WebManager.isPortalBridgeAp()) {
            ctx.connBadge = "WIFI:PORTAL";
            ctx.connInverted = true;
        } else {
            ctx.connBadge = WebManager.isStaMode() ? (active ? "WIFI:LAN CON" : "WIFI:LAN")
                                                   : (active ? "WIFI:AP CON" : "WIFI:AP");
            ctx.connInverted = WebManager.isStaMode() || active;
        }
    } else if (mode == SYNC_BLE) {
        ctx.connBadge = BleSync.isConnected() ? "BT:CONNECTED" : "BT:WAITING";
        ctx.connInverted = BleSync.isConnected();
    } else if (UsbBridge.hasActiveClient()) {
        ctx.connBadge = "USB:CONNECTED";
        ctx.connInverted = true;
    }

    fillManagementInfo(ctx, mode);
    return ctx;
}
