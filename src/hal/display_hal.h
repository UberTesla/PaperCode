#pragma once

#include <stdint.h>

static constexpr uint8_t HAL_COLOR_BLACK = 0;
static constexpr uint8_t HAL_COLOR_WHITE = 1;
static constexpr uint8_t HAL_COLOR_TRANSPARENT = 255;

enum HalFont {
    HAL_FONT_12x16 = 0,
    HAL_FONT_ROBOTO_20,
    HAL_FONT_ROBOTO_32
};

enum DisplayRefreshKind {
    DISPLAY_REFRESH_NONE = 0,
    DISPLAY_REFRESH_FULL,
    DISPLAY_REFRESH_PARTIAL
};

class DisplayHal {
public:
    virtual ~DisplayHal() = default;

    virtual bool begin() = 0;
    virtual void powerOff() = 0;
    virtual void powerSleepLight() = 0;
    virtual void clearExpanderInterrupt() = 0;
    virtual bool readButtonS3() = 0;

    virtual void fillScreen(uint8_t color) = 0;
    virtual void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t color) = 0;
    virtual void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t color) = 0;
    virtual void drawLine(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint8_t color) = 0;
    virtual void drawCircle(int32_t x, int32_t y, int32_t r, uint8_t color) = 0;
    virtual void fillCircle(int32_t x, int32_t y, int32_t r, uint8_t color) = 0;
    virtual void drawPixel(int32_t x, int32_t y, uint8_t color) = 0;

    virtual void setFont(HalFont font) = 0;
    virtual void setTextColor(uint8_t fg, uint8_t bg = HAL_COLOR_TRANSPARENT) = 0;
    virtual void measureText(const char *text, int32_t &outW, int32_t &outH) = 0;
    virtual void drawString(const char *text, int32_t x, int32_t y) = 0;

    virtual void fullUpdate() = 0;
    virtual void partialUpdate(int32_t x, int32_t y, int32_t w, int32_t h) = 0;
};

DisplayHal *displayGetPlatformHal();
