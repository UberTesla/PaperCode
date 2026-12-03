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

    // Sun icon on the left side of the pill
    const int32_t sx = UI_LIGHT_X + 18;
    const int32_t sy = UI_PILL_Y + 16;
    if (isOn) {
        epd->fillCircle(sx, sy, 5, fg);
        epd->drawLine(sx, sy - 10, sx, sy - 7, fg);
        epd->drawLine(sx, sy + 7, sx, sy + 10, fg);
        epd->drawLine(sx - 10, sy, sx - 7, sy, fg);
        epd->drawLine(sx + 7, sy, sx + 10, sy, fg);
        epd->drawLine(sx - 7, sy - 7, sx - 5, sy - 5, fg);
        epd->drawLine(sx + 5, sy + 5, sx + 7, sy + 7, fg);
        epd->drawLine(sx + 7, sy - 7, sx + 5, sy - 5, fg);
        epd->drawLine(sx - 5, sy + 5, sx - 7, sy + 7, fg);
    } else {
        epd->drawCircle(sx, sy, 6, fg);
    }

    // 3 level bars on the right side of the pill (Slot 1 / 2 / 3)
    const int fallbackBars = (pct <= FRONTLIGHT_BAR_LOW_MAX) ? 1 : ((pct <= FRONTLIGHT_BAR_MED_MAX) ? 2 : 3);
    const int activeBars = !isOn ? 0 : ((lightSlot >= 1 && lightSlot <= LIGHT_PRESET_COUNT) ? lightSlot : fallbackBars);
    const int32_t barBaseY = UI_PILL_Y + 24;
    const int32_t barH[3] = {6, 10, 14};
    for (int i = 0; i < 3; i++) {
        const int32_t bx = UI_LIGHT_X + 36 + i * 8;
        const int32_t by = barBaseY - barH[i];
        if (i < activeBars) {
            epd->fillRect(bx, by, 5, barH[i], fg);
        } else {
            epd->drawRect(bx, by, 5, barH[i], fg);
        }
    }
}

void drawCrescentMoon(FASTEPD *epd, int32_t cx, int32_t cy, uint8_t fg, uint8_t bg) {
    epd->fillCircle(cx, cy, 9, fg);
    epd->fillCircle(cx + 5, cy - 3, 8, bg);
}

void drawSleepIconPill(FASTEPD *epd, bool sleepEnabled, bool sleeping) {
    if (sleeping) {
        epd->fillRect(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, BBEP_BLACK);
        drawCrescentMoon(epd, UI_SLEEP_X + 22, UI_PILL_Y + 16, BBEP_WHITE, BBEP_BLACK);
        epd->setFont(FONT_12x16);
        epd->setTextColor(BBEP_WHITE, BBEP_TRANSPARENT);
        epd->drawString("Zz", UI_SLEEP_X + 42, UI_PILL_Y + 8);
        return;
    }

    epd->fillRect(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, BBEP_WHITE);
    epd->drawRect(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, BBEP_BLACK);

    const int32_t cx = UI_SLEEP_X + 38;
    const int32_t cy = UI_PILL_Y + 16;
    drawCrescentMoon(epd, cx, cy, BBEP_BLACK, BBEP_WHITE);

    if (!sleepEnabled) {
        // Diagonal slash across moon when auto-sleep is disabled
        epd->drawLine(cx - 12, cy - 10, cx + 12, cy + 10, BBEP_BLACK);
        epd->drawLine(cx - 11, cy - 10, cx + 13, cy + 10, BBEP_BLACK);
    }
}

}  // namespace

void DisplayManager::drawPill(int32_t x, int32_t y, int32_t w, int32_t h, const String &label, bool inverted) {
    FASTEPD *epd = displayGetEpd();
    if (inverted) {
        epd->fillRect(x, y, w, h, BBEP_BLACK);
    } else {
        epd->fillRect(x, y, w, h, BBEP_WHITE);
        epd->drawRect(x, y, w, h, BBEP_BLACK);
    }
    drawCenteredText(label, y + 8, x + 4, x + w - 4, false, inverted ? BBEP_WHITE : BBEP_BLACK);
}

void DisplayManager::drawBatteryAndCharge(const PowerStatus &ps) {
    FASTEPD *epd = displayGetEpd();

    // Draw lightning bolt icon in gap before battery when actively charging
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
    if (fillW > 0) {
        epd->fillRect(UI_BATT_ICON_X + 3, UI_BATT_ICON_Y + 3, fillW, UI_BATT_ICON_H - 6, BBEP_BLACK);
    }

    char battStr[24];
    if (!ps.hasBattery) {
        snprintf(battStr, sizeof(battStr), (ps.chargeState == CHARGE_CHARGING) ? "CHG USB" : "USB PWR");
    } else if (ps.chargeState == CHARGE_CHARGING) {
        snprintf(battStr, sizeof(battStr), "CHG %d%%", ps.percent);
    } else if (ps.chargeState == CHARGE_FULL) {
        snprintf(battStr, sizeof(battStr), "FULL %d%%", ps.percent);
    } else {
        snprintf(battStr, sizeof(battStr), "%d%% %.1fV", ps.percent, ps.voltageV);
    }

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
        String storText = ctx.isSD ? "SD" : "FLASH";
        if (ctx.playlistName.length() > 0) {
            storText += " | " + ctx.playlistName;
        }
        drawCenteredText(storText, UI_STATUS_TEXT_Y, UI_CONN_MIN_X, UI_CONN_MAX_X, false, BBEP_BLACK);
    }

    drawLightIconPill(epd, ctx.frontlight, ctx.lightSlot);
    drawSleepIconPill(epd, ctx.sleepEnabled, ctx.sleeping);
    drawBatteryAndCharge(ctx.power);
}
