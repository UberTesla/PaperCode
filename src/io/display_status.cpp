#include "display_manager.h"
#include "display_internal.h"
#include "../config/ui_config.h"

namespace {

void drawLightIconPill(FASTEPD *epd, uint8_t frontlightPwm, uint8_t lightSlot) {
    const uint8_t pct = PowerManager::pwmToPercent(frontlightPwm);
    const bool isOn = (pct > 0);
    const uint8_t fg = isOn ? BBEP_WHITE : BBEP_BLACK;

    if (isOn) {
        epd->fillRect(UI_LIGHT_X, UI_PILL_Y, UI_LIGHT_W, UI_PILL_H, BBEP_BLACK);
    } else {
        epd->fillRect(UI_LIGHT_X, UI_PILL_Y, UI_LIGHT_W, UI_PILL_H, BBEP_WHITE);
        epd->drawRect(UI_LIGHT_X, UI_PILL_Y, UI_LIGHT_W, UI_PILL_H, BBEP_BLACK);
    }

    // Sun icon on the left side of the wide top-center pill
    const int32_t sx = UI_LIGHT_X + 26;
    const int32_t sy = UI_PILL_Y + UI_PILL_H / 2;
    if (isOn) {
        epd->fillCircle(sx, sy, 6, fg);
        epd->drawLine(sx, sy - 12, sx, sy - 8, fg);
        epd->drawLine(sx, sy + 8, sx, sy + 12, fg);
        epd->drawLine(sx - 12, sy, sx - 8, sy, fg);
        epd->drawLine(sx + 8, sy, sx + 12, sy, fg);
        epd->drawLine(sx - 8, sy - 8, sx - 6, sy - 6, fg);
        epd->drawLine(sx + 6, sy + 6, sx + 8, sy + 8, fg);
        epd->drawLine(sx + 8, sy - 8, sx + 6, sy - 6, fg);
        epd->drawLine(sx - 6, sy + 6, sx - 8, sy + 8, fg);
    } else {
        epd->drawCircle(sx, sy, 7, fg);
    }

    // 3 level bars in the center
    const int fallbackBars = (pct <= FRONTLIGHT_BAR_LOW_MAX) ? 1 : ((pct <= FRONTLIGHT_BAR_MED_MAX) ? 2 : 3);
    const int activeBars = !isOn ? 0 : ((lightSlot >= 1 && lightSlot <= LIGHT_PRESET_COUNT) ? lightSlot : fallbackBars);
    const int32_t barBaseY = UI_PILL_Y + 29;
    const int32_t barH[3] = {8, 13, 18};
    for (int i = 0; i < 3; i++) {
        const int32_t bx = UI_LIGHT_X + 52 + i * 11;
        const int32_t by = barBaseY - barH[i];
        if (i < activeBars) epd->fillRect(bx, by, 7, barH[i], fg);
        else epd->drawRect(bx, by, 7, barH[i], fg);
    }

    // Brightness label on the right side of the top-center pill
    char lbl[8];
    if (!isOn) snprintf(lbl, sizeof(lbl), "OFF");
    else snprintf(lbl, sizeof(lbl), "%u%%", static_cast<unsigned int>(pct));
    epd->setFont(FONT_12x16);
    epd->setTextColor(fg, BBEP_TRANSPARENT);
    epd->drawString(lbl, UI_LIGHT_X + 94, UI_STATUS_TEXT_Y - 6);
}

void drawCrescentMoon(FASTEPD *epd, int32_t cx, int32_t cy, uint8_t fg, uint8_t bg) {
    epd->fillCircle(cx, cy, 9, fg);
    epd->fillCircle(cx + 5, cy - 3, 8, bg);
}

void drawSleepTogglePill(FASTEPD *epd, bool sleepEnabled) {
    epd->fillRect(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, BBEP_WHITE);
    epd->drawRect(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, BBEP_BLACK);
    const int32_t cx = UI_SLEEP_X + UI_SLEEP_W / 2;
    const int32_t cy = UI_PILL_Y + UI_PILL_H / 2;
    drawCrescentMoon(epd, cx, cy, BBEP_BLACK, BBEP_WHITE);
    if (!sleepEnabled) {
        epd->drawLine(cx - 12, cy - 10, cx + 12, cy + 10, BBEP_BLACK);
        epd->drawLine(cx - 11, cy - 10, cx + 13, cy + 10, BBEP_BLACK);
    }
}

void drawSleepNowPill(FASTEPD *epd, bool sleeping) {
    if (sleeping) {
        epd->fillRect(UI_SLEEP_NOW_X, UI_PILL_Y, UI_SLEEP_NOW_W, UI_PILL_H, BBEP_BLACK);
    } else {
        epd->fillRect(UI_SLEEP_NOW_X, UI_PILL_Y, UI_SLEEP_NOW_W, UI_PILL_H, BBEP_WHITE);
        epd->drawRect(UI_SLEEP_NOW_X, UI_PILL_Y, UI_SLEEP_NOW_W, UI_PILL_H, BBEP_BLACK);
    }
    epd->setFont(FONT_12x16);
    epd->setTextColor(sleeping ? BBEP_WHITE : BBEP_BLACK, BBEP_TRANSPARENT);
    epd->drawString("Zz", UI_SLEEP_NOW_X + 19, UI_PILL_Y + 12);
}

}  // namespace

void DisplayManager::drawPill(int32_t x, int32_t y, int32_t w, int32_t h, const String &label, bool inverted) {
    FASTEPD *epd = displayGetEpd();
    if (inverted) epd->fillRect(x, y, w, h, BBEP_BLACK);
    else {
        epd->fillRect(x, y, w, h, BBEP_WHITE);
        epd->drawRect(x, y, w, h, BBEP_BLACK);
    }
    drawCenteredText(label, y + (h - 16) / 2, x + 4, x + w - 4, false, inverted ? BBEP_WHITE : BBEP_BLACK);
}

void DisplayManager::drawBatteryAndCharge(const PowerStatus &ps) {
    FASTEPD *epd = displayGetEpd();

    if (ps.chargeState == CHARGE_CHARGING) {
        const int32_t bx = UI_BATT_ICON_X - 13;
        const int32_t by = UI_BATT_ICON_Y;
        epd->fillRect(bx + 4, by + 1, 4, 3, BBEP_BLACK);
        epd->fillRect(bx + 2, by + 4, 5, 3, BBEP_BLACK);
        epd->fillRect(bx + 1, by + 7, 8, 2, BBEP_BLACK);
        epd->fillRect(bx + 4, by + 9, 5, 3, BBEP_BLACK);
        epd->fillRect(bx + 3, by + 12, 4, 3, BBEP_BLACK);
    }

    epd->drawRect(UI_BATT_ICON_X, UI_BATT_ICON_Y, UI_BATT_ICON_W, UI_BATT_ICON_H, BBEP_BLACK);
    epd->fillRect(UI_BATT_ICON_X + UI_BATT_ICON_W, UI_BATT_ICON_Y + 4, 3, 8, BBEP_BLACK);
    const int fillW = ps.hasBattery ? map(ps.percent, 0, 100, 0, UI_BATT_ICON_W - 6) : (UI_BATT_ICON_W - 6);
    if (fillW > 0) epd->fillRect(UI_BATT_ICON_X + 3, UI_BATT_ICON_Y + 3, fillW, UI_BATT_ICON_H - 6, BBEP_BLACK);

    char battStr[24];
    if (!ps.hasBattery) snprintf(battStr, sizeof(battStr), (ps.chargeState == CHARGE_CHARGING) ? "CHG USB" : "USB PWR");
    else if (ps.chargeState == CHARGE_CHARGING) snprintf(battStr, sizeof(battStr), "CHG %d%%", ps.percent);
    else if (ps.chargeState == CHARGE_FULL) snprintf(battStr, sizeof(battStr), "FULL %d%%", ps.percent);
    else snprintf(battStr, sizeof(battStr), "%d%% %.1fV", ps.percent, ps.voltageV);

    epd->setFont(FONT_12x16);
    epd->setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);
    epd->drawString(battStr, UI_BATT_TEXT_X, UI_STATUS_TEXT_Y);
}

void DisplayManager::drawStatusBar(const StatusBarContext &ctx) {
    FASTEPD *epd = displayGetEpd();
    epd->fillRect(0, 0, DISPLAY_WIDTH, UI_STATUS_BAR_H, BBEP_WHITE);
    epd->drawLine(0, UI_STATUS_BAR_H, DISPLAY_WIDTH - 1, UI_STATUS_BAR_H, BBEP_BLACK);

    epd->setFont(FONT_12x16);
    epd->setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);

    char badge[24];
    const unsigned int cur = (ctx.total == 0) ? 0U : static_cast<unsigned int>(ctx.index + 1);
    snprintf(badge, sizeof(badge), "[%u/%u]", cur, static_cast<unsigned int>(ctx.total));
    epd->drawString(badge, UI_BADGE_X, UI_STATUS_TEXT_Y);

    if (ctx.connBadge.length() > 0) {
        drawPill(UI_CONN_MIN_X, UI_PILL_Y, UI_CONN_MAX_X - UI_CONN_MIN_X, UI_PILL_H, ctx.connBadge, ctx.connInverted);
    } else {
        String storText = ctx.storageLabel.length() > 0 ? ctx.storageLabel : (ctx.isSD ? "SD" : "FLASH");
        storText.toUpperCase();
        if (storText == "NONE") storText = "NO FS";
        if (ctx.playlistName.length() > 0) storText += " | " + ctx.playlistName;
        drawCenteredText(storText, UI_STATUS_TEXT_Y, UI_CONN_MIN_X, UI_CONN_MAX_X, false, BBEP_BLACK);
    }

    drawLightIconPill(epd, ctx.frontlight, ctx.lightSlot);
    drawSleepTogglePill(epd, ctx.sleepEnabled);
    drawSleepNowPill(epd, ctx.sleeping);
    drawBatteryAndCharge(ctx.power);
}

void displayDrawButton(FASTEPD *epd, int32_t x, int32_t y, int32_t w, int32_t h,
                       const String &txt, bool inverted, bool disabled) {
    if (disabled) {
        epd->fillRect(x, y, w, h, BBEP_WHITE);
        epd->setFont(FONT_12x16);
        BB_RECT rect = {0, 0, 0, 0};
        epd->getStringBox(txt.c_str(), &rect);
        int32_t tx = x + (w - rect.w) / 2;
        if (tx < x + 4) tx = x + 4;
        epd->setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);
        epd->drawString(txt.c_str(), tx, y + (h - 16) / 2);

        for (int32_t py = y + 1; py < y + h - 1; py++) {
            for (int32_t px = x + 1 + (py & 1); px < x + w - 1; px += 2) {
                epd->drawPixelFast(px, py, BBEP_WHITE);
            }
        }
        for (int32_t px = x; px < x + w; px++) {
            const uint8_t c = (((px - x) & 2) == 0) ? BBEP_BLACK : BBEP_WHITE;
            epd->drawPixelFast(px, y, c);
            epd->drawPixelFast(px, y + h - 1, c);
        }
        for (int32_t py = y; py < y + h; py++) {
            const uint8_t c = (((py - y) & 2) == 0) ? BBEP_BLACK : BBEP_WHITE;
            epd->drawPixelFast(x, py, c);
            epd->drawPixelFast(x + w - 1, py, c);
        }
        return;
    }

    if (inverted) epd->fillRect(x, y, w, h, BBEP_BLACK);
    else {
        epd->fillRect(x, y, w, h, BBEP_WHITE);
        epd->drawRect(x, y, w, h, BBEP_BLACK);
    }
    epd->setFont(FONT_12x16);
    BB_RECT rect = {0, 0, 0, 0};
    epd->getStringBox(txt.c_str(), &rect);
    int32_t tx = x + (w - rect.w) / 2;
    if (tx < x + 4) tx = x + 4;
    epd->setTextColor(inverted ? BBEP_WHITE : BBEP_BLACK, BBEP_TRANSPARENT);
    epd->drawString(txt.c_str(), tx, y + (h - 16) / 2);
}
