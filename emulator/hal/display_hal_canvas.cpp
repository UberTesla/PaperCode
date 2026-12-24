#ifdef PAPERCODE_EMULATOR

#include "hal/display_hal.h"
#include "config/ui_config.h"
#include "canvas_fonts.h"
#include <Arduino.h>
#include <cstring>

bool emuReadS3Button();

namespace {

static constexpr size_t FB_BYTES = static_cast<size_t>(DISPLAY_WIDTH) * static_cast<size_t>(DISPLAY_HEIGHT);

class CanvasDisplayHal : public DisplayHal {
public:
    CanvasDisplayHal() {
        std::memset(_drawBuf, HAL_COLOR_WHITE, FB_BYTES);
        std::memset(_shownBuf, HAL_COLOR_WHITE, FB_BYTES);
    }

    bool begin() override {
        std::memset(_drawBuf, HAL_COLOR_WHITE, FB_BYTES);
        std::memset(_shownBuf, HAL_COLOR_WHITE, FB_BYTES);
        _sleepLocked = false;
        return true;
    }

    void powerOff() override { _sleepLocked = true; }
    void powerSleepLight() override { _sleepLocked = true; }
    void clearExpanderInterrupt() override {}
    bool readButtonS3() override { return emuReadS3Button(); }
    void releaseSleepLock() { _sleepLocked = false; }

    void fillScreen(uint8_t color) override {
        std::memset(_drawBuf, (color == HAL_COLOR_BLACK) ? HAL_COLOR_BLACK : HAL_COLOR_WHITE, FB_BYTES);
    }

    void drawPixel(int32_t x, int32_t y, uint8_t color) override {
        if (color == HAL_COLOR_TRANSPARENT) return;
        if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) return;
        _drawBuf[static_cast<size_t>(y) * DISPLAY_WIDTH + static_cast<size_t>(x)] =
            (color == HAL_COLOR_BLACK) ? HAL_COLOR_BLACK : HAL_COLOR_WHITE;
    }

    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t color) override {
        if (w <= 0 || h <= 0 || color == HAL_COLOR_TRANSPARENT) return;
        const int32_t x0 = max<int32_t>(0, x);
        const int32_t y0 = max<int32_t>(0, y);
        const int32_t x1 = min<int32_t>(DISPLAY_WIDTH, x + w);
        const int32_t y1 = min<int32_t>(DISPLAY_HEIGHT, y + h);
        const uint8_t val = (color == HAL_COLOR_BLACK) ? HAL_COLOR_BLACK : HAL_COLOR_WHITE;
        for (int32_t py = y0; py < y1; py++) {
            std::memset(_drawBuf + static_cast<size_t>(py) * DISPLAY_WIDTH + x0, val, static_cast<size_t>(x1 - x0));
        }
    }

    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t color) override {
        if (w <= 0 || h <= 0) return;
        fillRect(x, y, w, 1, color);
        fillRect(x, y + h - 1, w, 1, color);
        fillRect(x, y, 1, h, color);
        fillRect(x + w - 1, y, 1, h, color);
    }

    void drawLine(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint8_t color) override {
        int32_t dx = abs(x2 - x1), sx = (x1 < x2) ? 1 : -1;
        int32_t dy = -abs(y2 - y1), sy = (y1 < y2) ? 1 : -1;
        int32_t err = dx + dy;
        while (true) {
            drawPixel(x1, y1, color);
            if (x1 == x2 && y1 == y2) break;
            const int32_t e2 = 2 * err;
            if (e2 >= dy) { err += dy; x1 += sx; }
            if (e2 <= dx) { err += dx; y1 += sy; }
        }
    }

    void drawCircle(int32_t cx, int32_t cy, int32_t r, uint8_t color) override {
        if (r < 0) return;
        int32_t x = r, y = 0, err = 1 - x;
        while (x >= y) {
            drawPixel(cx + x, cy + y, color); drawPixel(cx + y, cy + x, color);
            drawPixel(cx - y, cy + x, color); drawPixel(cx - x, cy + y, color);
            drawPixel(cx - x, cy - y, color); drawPixel(cx - y, cy - x, color);
            drawPixel(cx + y, cy - x, color); drawPixel(cx + x, cy - y, color);
            y++;
            if (err < 0) err += 2 * y + 1;
            else { x--; err += 2 * (y - x + 1); }
        }
    }

    void fillCircle(int32_t cx, int32_t cy, int32_t r, uint8_t color) override {
        if (r < 0) return;
        for (int32_t dy = -r; dy <= r; dy++) {
            for (int32_t dx = -r; dx <= r; dx++) {
                if (dx * dx + dy * dy <= r * r) drawPixel(cx + dx, cy + dy, color);
            }
        }
    }

    void setFont(HalFont font) override { _font = font; }
    void setTextColor(uint8_t fg, uint8_t bg) override { _fg = fg; _bg = bg; }

    void measureText(const char *text, int32_t &outW, int32_t &outH) override {
        emu_fonts::measureText(_font, text, outW, outH);
    }

    void drawString(const char *text, int32_t x, int32_t y) override {
        if (!text || !text[0]) return;
        if (_font == HAL_FONT_12x16) emu_fonts::drawString12x16(this, text, x, y, _fg, _bg);
        else emu_fonts::drawStringBbFont(this, _font, text, x, y, _fg, _bg);
    }

    void fullUpdate() override {
        if (_sleepLocked) return;
        std::memcpy(_shownBuf, _drawBuf, FB_BYTES);
        _lastKind = DISPLAY_REFRESH_FULL;
        _fullCount++;
        _dirtyX = 0; _dirtyY = 0; _dirtyW = DISPLAY_WIDTH; _dirtyH = DISPLAY_HEIGHT;
        _refreshSeq++;
    }

    void partialUpdate(int32_t x, int32_t y, int32_t w, int32_t h) override {
        if (_sleepLocked) return;
        const int32_t x0 = max<int32_t>(0, x), y0 = max<int32_t>(0, y);
        const int32_t x1 = min<int32_t>(DISPLAY_WIDTH, x + w), y1 = min<int32_t>(DISPLAY_HEIGHT, y + h);
        if (x1 <= x0 || y1 <= y0) return;
        for (int32_t py = y0; py < y1; py++) {
            const size_t off = static_cast<size_t>(py) * DISPLAY_WIDTH + x0;
            std::memcpy(_shownBuf + off, _drawBuf + off, static_cast<size_t>(x1 - x0));
        }
        _lastKind = DISPLAY_REFRESH_PARTIAL;
        _partialCount++;
        _dirtyX = x0; _dirtyY = y0; _dirtyW = x1 - x0; _dirtyH = y1 - y0;
        _refreshSeq++;
    }

    const uint8_t *shownBuffer() const { return _shownBuf; }
    uint32_t refreshSeq() const { return _refreshSeq; }
    DisplayRefreshKind lastKind() const { return _lastKind; }
    uint32_t fullCount() const { return _fullCount; }
    uint32_t partialCount() const { return _partialCount; }
    void getDirtyRect(int32_t out4[4]) const {
        out4[0] = _dirtyX; out4[1] = _dirtyY; out4[2] = _dirtyW; out4[3] = _dirtyH;
    }

private:
    uint8_t _drawBuf[FB_BYTES];
    uint8_t _shownBuf[FB_BYTES];
    HalFont _font = HAL_FONT_12x16;
    uint8_t _fg = HAL_COLOR_BLACK;
    uint8_t _bg = HAL_COLOR_TRANSPARENT;
    bool _sleepLocked = false;
    uint32_t _refreshSeq = 0;
    DisplayRefreshKind _lastKind = DISPLAY_REFRESH_NONE;
    uint32_t _fullCount = 0;
    uint32_t _partialCount = 0;
    int32_t _dirtyX = 0, _dirtyY = 0, _dirtyW = DISPLAY_WIDTH, _dirtyH = DISPLAY_HEIGHT;
};

CanvasDisplayHal canvasHal;

}  // namespace

DisplayHal *displayGetPlatformHal() { return &canvasHal; }
const uint8_t *emuCanvasFramebuffer() { return canvasHal.shownBuffer(); }
uint32_t emuCanvasRefreshSeq() { return canvasHal.refreshSeq(); }
int32_t emuCanvasLastRefreshKind() { return static_cast<int32_t>(canvasHal.lastKind()); }
uint32_t emuCanvasFullRefreshCount() { return canvasHal.fullCount(); }
uint32_t emuCanvasPartialRefreshCount() { return canvasHal.partialCount(); }
void emuCanvasDirtyRect(int32_t out4[4]) { canvasHal.getDirtyRect(out4); }
void emuReleaseSleepLock() { canvasHal.releaseSleepLock(); }

#endif  // PAPERCODE_EMULATOR
