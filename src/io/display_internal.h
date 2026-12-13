#pragma once

#include <FastEPD.h>

FASTEPD *displayGetEpd();
void displayRectCallback(int32_t x, int32_t y, int32_t w, int32_t h, bool black, void *ctx);
void displayDrawButton(FASTEPD *epd, int32_t x, int32_t y, int32_t w, int32_t h,
                       const String &txt, bool inverted, bool disabled = false);
