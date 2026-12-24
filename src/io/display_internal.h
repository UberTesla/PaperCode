#pragma once

#include <Arduino.h>
#include "../hal/display_hal.h"

DisplayHal *displayGetHal();
void displayRectCallback(int32_t x, int32_t y, int32_t w, int32_t h, bool black, void *ctx);
void displayDrawButton(DisplayHal *hal, int32_t x, int32_t y, int32_t w, int32_t h,
                       const String &txt, bool inverted, bool disabled = false);
