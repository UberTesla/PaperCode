#include "display_manager.h"
#include "display_internal.h"
#include "../config/ui_config.h"
#include "../core/barcode_engine.h"

void DisplayManager::showWifiPortal(const String &ssid, const String &pass, const String &ip,
                                    const String &apMac, int clients, bool hasSavedWifi) {
    if (!_initialized) return;
    FASTEPD *epd = displayGetEpd();

    epd->fillScreen(BBEP_WHITE);
    epd->fillRect(0, 0, DISPLAY_WIDTH, UI_WIFI_HEADER_H, BBEP_BLACK);
    String hdr = "WI-FI OFFLINE AP SYNC MODE";
    if (clients > 0) hdr += " (" + String(clients) + " CLIENT)";
    drawCenteredText(hdr, 17, 0, DISPLAY_WIDTH, false, BBEP_WHITE);

    drawCenteredText("AP MAC: " + apMac + "  |  Join hotspot or configure Wi-Fi in Web App",
                     UI_WIFI_SUB_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);

    epd->drawRect(UI_WIFI_LEFT_X, UI_WIFI_BOX_Y, UI_WIFI_BOX_W, UI_WIFI_BOX_H, BBEP_BLACK);
    drawCenteredText("1. Scan to Join Wi-Fi", 125, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    String wifiPayload = "WIFI:S:" + ssid + ";T:WPA;P:" + pass + ";;";
    BarcodeEngine::renderQRCode(
        wifiPayload, UI_WIFI_LEFT_X + (UI_WIFI_BOX_W - UI_WIFI_QR_SIZE) / 2, UI_WIFI_QR_Y,
        UI_WIFI_QR_SIZE, UI_WIFI_QR_SIZE, displayRectCallback, epd
    );
    drawCenteredText("SSID: " + ssid, 396, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText("Pass: " + pass, 422, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);

    epd->drawRect(UI_WIFI_RIGHT_X, UI_WIFI_BOX_Y, UI_WIFI_BOX_W, UI_WIFI_BOX_H, BBEP_BLACK);
    drawCenteredText("2. Scan to Open Web App", 125, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    String urlPayload = "http://" + ip;
    BarcodeEngine::renderQRCode(
        urlPayload, UI_WIFI_RIGHT_X + (UI_WIFI_BOX_W - UI_WIFI_QR_SIZE) / 2, UI_WIFI_QR_Y,
        UI_WIFI_QR_SIZE, UI_WIFI_QR_SIZE, displayRectCallback, epd
    );
    drawCenteredText("URL: " + urlPayload, 396, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText("Or open browser to " + ip, 422, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);

    drawSyncFooter(hasSavedWifi ? "Switch to LAN" : "Switch to BLE");
    updateScreen();
}

void DisplayManager::showWifiLanPortal(const String &ssid, const String &ip, const String &mdnsHost,
                                       const String &staMac, const String &portalUrl) {
    if (!_initialized) return;
    FASTEPD *epd = displayGetEpd();

    epd->fillScreen(BBEP_WHITE);
    epd->fillRect(0, 0, DISPLAY_WIDTH, UI_WIFI_HEADER_H, BBEP_BLACK);
    drawCenteredText("WI-FI LAN SYNC (CONNECTED)", 17, 0, DISPLAY_WIDTH, false, BBEP_WHITE);

    if (portalUrl.length() > 0) {
        drawCenteredText("CAPTIVE PORTAL DETECTED! Open Web App -> Wi-Fi to accept",
                         UI_WIFI_SUB_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);
    } else {
        drawCenteredText("Wi-Fi: " + ssid + "  |  MAC: " + staMac,
                         UI_WIFI_SUB_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);
    }

    String urlIp = "http://" + ip;
    String urlMdns = "http://" + mdnsHost + ".local";

    const int32_t qrSize = 250;
    const int32_t boxW = 500;
    const int32_t boxX = (DISPLAY_WIDTH - boxW) / 2;
    epd->drawRect(boxX, 104, boxW, 354, BBEP_BLACK);
    drawCenteredText("Scan QR to Open Web Manager", 118, boxX, boxX + boxW, false, BBEP_BLACK);

    BarcodeEngine::renderQRCode(
        urlIp, (DISPLAY_WIDTH - qrSize) / 2, 144, qrSize, qrSize, displayRectCallback, epd
    );

    drawCenteredText(urlIp, 406, boxX, boxX + boxW, false, BBEP_BLACK);
    drawCenteredText("or " + urlMdns + " (Desktop)", 432, boxX, boxX + boxW, false, BBEP_BLACK);

    drawSyncFooter("Switch to BLE");
    updateScreen();
}

void DisplayManager::showWifiPortalBridge(const String &staSsid, const String &staMac, const String &apSsid,
                                          const String &apPass, const String &apIp, const String &portalSummary) {
    if (!_initialized) return;
    FASTEPD *epd = displayGetEpd();

    epd->fillScreen(BBEP_WHITE);
    epd->fillRect(0, 0, DISPLAY_WIDTH, UI_WIFI_HEADER_H, BBEP_BLACK);
    drawCenteredText("CAPTIVE PORTAL - AP+STA BRIDGE", 17, 0, DISPLAY_WIDTH, false, BBEP_WHITE);
    drawCenteredText("Accept portal for " + staSsid + "  |  MAC: " + staMac,
                     UI_WIFI_SUB_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);

    epd->drawRect(UI_WIFI_LEFT_X, UI_WIFI_BOX_Y, UI_WIFI_BOX_W, UI_WIFI_BOX_H, BBEP_BLACK);
    drawCenteredText("1. Join PaperCode AP", 125, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    String wifiPayload = "WIFI:S:" + apSsid + ";T:WPA;P:" + apPass + ";;";
    BarcodeEngine::renderQRCode(
        wifiPayload, UI_WIFI_LEFT_X + (UI_WIFI_BOX_W - UI_WIFI_QR_SIZE) / 2, UI_WIFI_QR_Y,
        UI_WIFI_QR_SIZE, UI_WIFI_QR_SIZE, displayRectCallback, epd
    );
    drawCenteredText("SSID: " + apSsid, 396, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText("Pass: " + apPass, 422, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);

    epd->drawRect(UI_WIFI_RIGHT_X, UI_WIFI_BOX_Y, UI_WIFI_BOX_W, UI_WIFI_BOX_H, BBEP_BLACK);
    drawCenteredText("2. Open Web App -> Wi-Fi", 125, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    String urlPayload = "http://" + apIp;
    BarcodeEngine::renderQRCode(
        urlPayload, UI_WIFI_RIGHT_X + (UI_WIFI_BOX_W - UI_WIFI_QR_SIZE) / 2, UI_WIFI_QR_Y,
        UI_WIFI_QR_SIZE, UI_WIFI_QR_SIZE, displayRectCallback, epd
    );
    drawCenteredText("Open: " + urlPayload, 396, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText(portalSummary.length() > 0 ? portalSummary : "Portal check active",
                     422, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);

    drawSyncFooter("Retry Portal");
    updateScreen();
}

void DisplayManager::showBlePortal(const String &deviceName, const String &bleMac, bool connected, const String &companionUrl) {
    if (!_initialized) return;
    FASTEPD *epd = displayGetEpd();

    epd->fillScreen(BBEP_WHITE);
    epd->fillRect(0, 0, DISPLAY_WIDTH, UI_WIFI_HEADER_H, BBEP_BLACK);
    drawCenteredText("BLUETOOTH (BLE) SYNC MODE", 17, 0, DISPLAY_WIDTH, false, BBEP_WHITE);

    String statusLine = connected ? "Status: Device Connected via BLE" : "Status: Advertising - Waiting for Phone/PC...";
    drawCenteredText(statusLine, UI_WIFI_SUB_Y, UI_TITLE_MIN_X, UI_TITLE_MAX_X, false, BBEP_BLACK);

    epd->drawRect(UI_WIFI_LEFT_X, UI_WIFI_BOX_Y, UI_WIFI_BOX_W, UI_WIFI_BOX_H, BBEP_BLACK);
    drawCenteredText("Bluetooth Name", 130, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText(deviceName, 162, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText("BLE MAC Address", 210, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText(bleMac, 240, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText("Service: Nordic UART", 290, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText("Open Companion in Chrome", 340, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    drawCenteredText("(Android/Desktop/Bluefy)", 372, UI_WIFI_LEFT_X, UI_WIFI_LEFT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);

    epd->drawRect(UI_WIFI_RIGHT_X, UI_WIFI_BOX_Y, UI_WIFI_BOX_W, UI_WIFI_BOX_H, BBEP_BLACK);
    drawCenteredText("Companion Web App (HTTPS)", 125, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);
    BarcodeEngine::renderQRCode(
        companionUrl, UI_WIFI_RIGHT_X + (UI_WIFI_BOX_W - UI_WIFI_QR_SIZE) / 2, UI_WIFI_QR_Y,
        UI_WIFI_QR_SIZE, UI_WIFI_QR_SIZE, displayRectCallback, epd
    );
    drawCenteredText("Scan in Android Chrome", 410, UI_WIFI_RIGHT_X, UI_WIFI_RIGHT_X + UI_WIFI_BOX_W, false, BBEP_BLACK);

    drawSyncFooter("Switch to AP");
    updateScreen();
}
