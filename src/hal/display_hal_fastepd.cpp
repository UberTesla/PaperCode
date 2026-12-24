#ifndef PAPERCODE_EMULATOR

#include "display_hal.h"
#include "../config/hardware_pins.h"
#include "../config/ui_config.h"
#include "../config/roboto_black_20.h"
#include "../config/roboto_black_32.h"
#include <Arduino.h>
#include <FastEPD.h>
#include <driver/gpio.h>

namespace {

FASTEPD epaper;

class FastEpdHal : public DisplayHal {
public:
    bool begin() override {
        int rc = epaper.initPanel(EPD_PANEL_TYPE, EPD_BUS_SPEED_HZ);
        if (rc != BBEP_SUCCESS) {
            Serial.printf("[DISPLAY] FastEPD initPanel failed (rc=%d)\n", rc);
            return false;
        }

        // FastEPD's EPDIY_V7 assigns ioDCDummy = 0 (PIN_BTN_BOOT), taking over GPIO 0 as an output.
        gpio_reset_pin(static_cast<gpio_num_t>(PIN_BTN_BOOT));
        pinMode(PIN_BTN_BOOT, INPUT_PULLUP);

        rc = epaper.setPanelSize(DISPLAY_WIDTH, DISPLAY_HEIGHT);
        if (rc != BBEP_SUCCESS) {
            Serial.printf("[DISPLAY] FastEPD setPanelSize failed (rc=%d)\n", rc);
            return false;
        }

        epaper.ioPinMode(PIN_PCA_BTN_S3, INPUT);
        clearExpanderInterrupt();

        epaper.setMode(BB_MODE_1BPP);
        rc = epaper.clearWhite(false);
        if (rc != BBEP_SUCCESS) {
            Serial.printf("[DISPLAY] Warning: clearWhite returned rc=%d\n", rc);
        }

        Serial.println("[DISPLAY] FastEPD T5-S3-Pro (960x540) initialized.");
        return true;
    }

    void powerOff() override {
        epaper.einkPower(0);
        epaper.deInit();
    }

    void powerSleepLight() override {
        epaper.einkPower(0);
    }

    void clearExpanderInterrupt() override {
        (void)epaper.ioRead(0);
        (void)epaper.ioRead(PIN_PCA_BTN_S3);
    }

    bool readButtonS3() override {
        return (epaper.ioRead(PIN_PCA_BTN_S3) == 0);
    }

    void fillScreen(uint8_t color) override {
        epaper.fillScreen(color);
    }

    void fillRect(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t color) override {
        epaper.fillRect(x, y, w, h, color);
    }

    void drawRect(int32_t x, int32_t y, int32_t w, int32_t h, uint8_t color) override {
        epaper.drawRect(x, y, w, h, color);
    }

    void drawLine(int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint8_t color) override {
        epaper.drawLine(x1, y1, x2, y2, color);
    }

    void drawCircle(int32_t x, int32_t y, int32_t r, uint8_t color) override {
        epaper.drawCircle(x, y, r, color);
    }

    void fillCircle(int32_t x, int32_t y, int32_t r, uint8_t color) override {
        epaper.fillCircle(x, y, r, color);
    }

    void drawPixel(int32_t x, int32_t y, uint8_t color) override {
        if (x < 0 || x >= DISPLAY_WIDTH || y < 0 || y >= DISPLAY_HEIGHT) return;
        epaper.drawPixelFast(x, y, color);
    }

    void setFont(HalFont font) override {
        if (font == HAL_FONT_ROBOTO_32) epaper.setFont(Roboto_Black_32);
        else if (font == HAL_FONT_ROBOTO_20) epaper.setFont(Roboto_Black_20);
        else epaper.setFont(FONT_12x16);
    }

    void setTextColor(uint8_t fg, uint8_t bg) override {
        epaper.setTextColor(fg, bg);
    }

    void measureText(const char *text, int32_t &outW, int32_t &outH) override {
        BB_RECT rect = {0, 0, 0, 0};
        epaper.getStringBox(text ? text : "", &rect);
        outW = rect.w;
        outH = rect.h;
    }

    void drawString(const char *text, int32_t x, int32_t y) override {
        if (!text) return;
        epaper.drawString(text, x, y);
    }

    void fullUpdate() override {
        epaper.fullUpdate(CLEAR_FAST, false);
    }

    void partialUpdate(int32_t /*x*/, int32_t y, int32_t /*w*/, int32_t h) override {
        epaper.partialUpdate(false, y, y + h - 1);
    }
};

FastEpdHal fastEpdHal;

}  // namespace

DisplayHal *displayGetPlatformHal() {
    return &fastEpdHal;
}

#endif  // PAPERCODE_EMULATOR
