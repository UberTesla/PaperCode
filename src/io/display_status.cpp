#include "display_manager.h"
#include "display_internal.h"
#include "../config/ui_config.h"

namespace {

void drawLightIconPill(DisplayHal *hal, uint8_t frontlightPwm, uint8_t lightSlot) {
    const uint8_t pct = PowerManager::pwmToPercent(frontlightPwm);
    const bool isOn = (pct > 0);
    const uint8_t fg = isOn ? HAL_COLOR_WHITE : HAL_COLOR_BLACK;

    if (isOn) {
        hal->fillRect(UI_LIGHT_X, UI_PILL_Y, UI_LIGHT_W, UI_PILL_H, HAL_COLOR_BLACK);
    } else {
        hal->fillRect(UI_LIGHT_X, UI_PILL_Y, UI_LIGHT_W, UI_PILL_H, HAL_COLOR_WHITE);
        hal->drawRect(UI_LIGHT_X, UI_PILL_Y, UI_LIGHT_W, UI_PILL_H, HAL_COLOR_BLACK);
    }

    // Sun icon on the left side of the wide top-center pill
    const int32_t sx = UI_LIGHT_X + 26;
    const int32_t sy = UI_PILL_Y + UI_PILL_H / 2;
    if (isOn) {
        hal->fillCircle(sx, sy, 6, fg);
        hal->drawLine(sx, sy - 12, sx, sy - 8, fg);
        hal->drawLine(sx, sy + 8, sx, sy + 12, fg);
        hal->drawLine(sx - 12, sy, sx - 8, sy, fg);
        hal->drawLine(sx + 8, sy, sx + 12, sy, fg);
        hal->drawLine(sx - 8, sy - 8, sx - 6, sy - 6, fg);
        hal->drawLine(sx + 6, sy + 6, sx + 8, sy + 8, fg);
        hal->drawLine(sx + 8, sy - 8, sx + 6, sy - 6, fg);
        hal->drawLine(sx - 6, sy + 6, sx - 8, sy + 8, fg);
    } else {
        hal->drawCircle(sx, sy, 7, fg);
    }

    // 3 level bars in the center
    const int fallbackBars = (pct <= FRONTLIGHT_BAR_LOW_MAX) ? 1 : ((pct <= FRONTLIGHT_BAR_MED_MAX) ? 2 : 3);
    const int activeBars = !isOn ? 0 : ((lightSlot >= 1 && lightSlot <= LIGHT_PRESET_COUNT) ? lightSlot : fallbackBars);
    const int32_t barBaseY = UI_PILL_Y + 29;
    const int32_t barH[3] = {8, 13, 18};
    for (int i = 0; i < 3; i++) {
        const int32_t bx = UI_LIGHT_X + 52 + i * 11;
        const int32_t by = barBaseY - barH[i];
        if (i < activeBars) hal->fillRect(bx, by, 7, barH[i], fg);
        else hal->drawRect(bx, by, 7, barH[i], fg);
    }

    // Brightness label on the right side of the top-center pill
    char lbl[8];
    if (!isOn) snprintf(lbl, sizeof(lbl), "OFF");
    else snprintf(lbl, sizeof(lbl), "%u%%", static_cast<unsigned int>(pct));
    hal->setFont(HAL_FONT_12x16);
    hal->setTextColor(fg, HAL_COLOR_TRANSPARENT);
    hal->drawString(lbl, UI_LIGHT_X + 94, UI_STATUS_TEXT_Y - 6);
}

void drawCrescentMoon(DisplayHal *hal, int32_t cx, int32_t cy, uint8_t fg, uint8_t bg) {
    hal->fillCircle(cx, cy, 9, fg);
    hal->fillCircle(cx + 5, cy - 3, 8, bg);
}

void drawSleepTogglePill(DisplayHal *hal, bool sleepEnabled) {
    hal->fillRect(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, HAL_COLOR_WHITE);
    hal->drawRect(UI_SLEEP_X, UI_PILL_Y, UI_SLEEP_W, UI_PILL_H, HAL_COLOR_BLACK);
    const int32_t cx = UI_SLEEP_X + UI_SLEEP_W / 2;
    const int32_t cy = UI_PILL_Y + UI_PILL_H / 2;
    drawCrescentMoon(hal, cx, cy, HAL_COLOR_BLACK, HAL_COLOR_WHITE);
    if (!sleepEnabled) {
        hal->drawLine(cx - 12, cy - 10, cx + 12, cy + 10, HAL_COLOR_BLACK);
        hal->drawLine(cx - 11, cy - 10, cx + 13, cy + 10, HAL_COLOR_BLACK);
    }
}

void drawSleepNowPill(DisplayHal *hal, bool sleeping) {
    if (sleeping) {
        hal->fillRect(UI_SLEEP_NOW_X, UI_PILL_Y, UI_SLEEP_NOW_W, UI_PILL_H, HAL_COLOR_BLACK);
    } else {
        hal->fillRect(UI_SLEEP_NOW_X, UI_PILL_Y, UI_SLEEP_NOW_W, UI_PILL_H, HAL_COLOR_WHITE);
        hal->drawRect(UI_SLEEP_NOW_X, UI_PILL_Y, UI_SLEEP_NOW_W, UI_PILL_H, HAL_COLOR_BLACK);
    }
    hal->setFont(HAL_FONT_12x16);
    hal->setTextColor(sleeping ? HAL_COLOR_WHITE : HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
    hal->drawString("Zz", UI_SLEEP_NOW_X + 19, UI_PILL_Y + 12);
}

}  // namespace

void DisplayManager::drawPill(int32_t x, int32_t y, int32_t w, int32_t h, const String &label, bool inverted) {
    DisplayHal *hal = displayGetHal();
    if (inverted) hal->fillRect(x, y, w, h, HAL_COLOR_BLACK);
    else {
        hal->fillRect(x, y, w, h, HAL_COLOR_WHITE);
        hal->drawRect(x, y, w, h, HAL_COLOR_BLACK);
    }
    drawCenteredText(label, y + (h - 16) / 2, x + 4, x + w - 4, false, inverted ? HAL_COLOR_WHITE : HAL_COLOR_BLACK);
}

void DisplayManager::drawBatteryAndCharge(const PowerStatus &ps) {
    DisplayHal *hal = displayGetHal();

    if (ps.chargeState == CHARGE_CHARGING) {
        const int32_t bx = UI_BATT_ICON_X - 13;
        const int32_t by = UI_BATT_ICON_Y;
        hal->fillRect(bx + 4, by + 1, 4, 3, HAL_COLOR_BLACK);
        hal->fillRect(bx + 2, by + 4, 5, 3, HAL_COLOR_BLACK);
        hal->fillRect(bx + 1, by + 7, 8, 2, HAL_COLOR_BLACK);
        hal->fillRect(bx + 4, by + 9, 5, 3, HAL_COLOR_BLACK);
        hal->fillRect(bx + 3, by + 12, 4, 3, HAL_COLOR_BLACK);
    }

    hal->drawRect(UI_BATT_ICON_X, UI_BATT_ICON_Y, UI_BATT_ICON_W, UI_BATT_ICON_H, HAL_COLOR_BLACK);
    hal->fillRect(UI_BATT_ICON_X + UI_BATT_ICON_W, UI_BATT_ICON_Y + 4, 3, 8, HAL_COLOR_BLACK);
    const int fillW = ps.hasBattery ? map(ps.percent, 0, 100, 0, UI_BATT_ICON_W - 6) : (UI_BATT_ICON_W - 6);
    if (fillW > 0) hal->fillRect(UI_BATT_ICON_X + 3, UI_BATT_ICON_Y + 3, fillW, UI_BATT_ICON_H - 6, HAL_COLOR_BLACK);

    char battStr[24];
    if (!ps.hasBattery) snprintf(battStr, sizeof(battStr), (ps.chargeState == CHARGE_CHARGING) ? "CHG USB" : "USB PWR");
    else if (ps.chargeState == CHARGE_CHARGING) snprintf(battStr, sizeof(battStr), "CHG %d%%", ps.percent);
    else if (ps.chargeState == CHARGE_FULL) snprintf(battStr, sizeof(battStr), "FULL %d%%", ps.percent);
    else snprintf(battStr, sizeof(battStr), "%d%% %.1fV", ps.percent, ps.voltageV);

    hal->setFont(HAL_FONT_12x16);
    hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
    hal->drawString(battStr, UI_BATT_TEXT_X, UI_STATUS_TEXT_Y);
}

void DisplayManager::drawStatusBar(const StatusBarContext &ctx) {
    DisplayHal *hal = displayGetHal();
    hal->fillRect(0, 0, DISPLAY_WIDTH, UI_STATUS_BAR_H, HAL_COLOR_WHITE);
    hal->drawLine(0, UI_STATUS_BAR_H, DISPLAY_WIDTH - 1, UI_STATUS_BAR_H, HAL_COLOR_BLACK);

    hal->setFont(HAL_FONT_12x16);
    hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);

    char badge[24];
    const unsigned int cur = (ctx.total == 0) ? 0U : static_cast<unsigned int>(ctx.index + 1);
    snprintf(badge, sizeof(badge), "[%u/%u]", cur, static_cast<unsigned int>(ctx.total));
    hal->drawString(badge, UI_BADGE_X, UI_STATUS_TEXT_Y);

    if (ctx.connBadge.length() > 0) {
        drawPill(UI_CONN_MIN_X, UI_PILL_Y, UI_CONN_MAX_X - UI_CONN_MIN_X, UI_PILL_H, ctx.connBadge, ctx.connInverted);
    } else {
        String storText = ctx.storageLabel.length() > 0 ? ctx.storageLabel : (ctx.isSD ? "SD" : "FLASH");
        storText.toUpperCase();
        if (storText == "NONE") storText = "NO FS";
        if (ctx.playlistName.length() > 0) storText += " | " + ctx.playlistName;
        drawCenteredText(storText, UI_STATUS_TEXT_Y, UI_CONN_MIN_X, UI_CONN_MAX_X, false, HAL_COLOR_BLACK);
    }

    drawLightIconPill(hal, ctx.frontlight, ctx.lightSlot);
    drawSleepTogglePill(hal, ctx.sleepEnabled);
    drawSleepNowPill(hal, ctx.sleeping);
    drawBatteryAndCharge(ctx.power);
}

void displayDrawButton(DisplayHal *hal, int32_t x, int32_t y, int32_t w, int32_t h,
                       const String &txt, bool inverted, bool disabled) {
    int32_t textW = 0;
    int32_t textH = 0;
    if (disabled) {
        hal->fillRect(x, y, w, h, HAL_COLOR_WHITE);
        hal->setFont(HAL_FONT_12x16);
        hal->measureText(txt.c_str(), textW, textH);
        int32_t tx = x + (w - textW) / 2;
        if (tx < x + 4) tx = x + 4;
        hal->setTextColor(HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
        hal->drawString(txt.c_str(), tx, y + (h - 16) / 2);

        for (int32_t py = y + 1; py < y + h - 1; py++) {
            for (int32_t px = x + 1 + (py & 1); px < x + w - 1; px += 2) {
                hal->drawPixel(px, py, HAL_COLOR_WHITE);
            }
        }
        for (int32_t px = x; px < x + w; px++) {
            const uint8_t c = (((px - x) & 2) == 0) ? HAL_COLOR_BLACK : HAL_COLOR_WHITE;
            hal->drawPixel(px, y, c);
            hal->drawPixel(px, y + h - 1, c);
        }
        for (int32_t py = y; py < y + h; py++) {
            const uint8_t c = (((py - y) & 2) == 0) ? HAL_COLOR_BLACK : HAL_COLOR_WHITE;
            hal->drawPixel(x, py, c);
            hal->drawPixel(x + w - 1, py, c);
        }
        return;
    }

    if (inverted) hal->fillRect(x, y, w, h, HAL_COLOR_BLACK);
    else {
        hal->fillRect(x, y, w, h, HAL_COLOR_WHITE);
        hal->drawRect(x, y, w, h, HAL_COLOR_BLACK);
    }
    hal->setFont(HAL_FONT_12x16);
    hal->measureText(txt.c_str(), textW, textH);
    int32_t tx = x + (w - textW) / 2;
    if (tx < x + 4) tx = x + 4;
    hal->setTextColor(inverted ? HAL_COLOR_WHITE : HAL_COLOR_BLACK, HAL_COLOR_TRANSPARENT);
    hal->drawString(txt.c_str(), tx, y + (h - 16) / 2);
}
