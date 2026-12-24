#pragma once

#include "hal/display_hal.h"
#include "config/roboto_black_20.h"
#include "config/roboto_black_32.h"
#include "font_12x16.h"
#include <Group5.h>
#include <g5dec.inl>
#include <cstring>

namespace emu_fonts {

inline void getBbFontBlob(HalFont font, const uint8_t *&outData, size_t &outSize) {
    if (font == HAL_FONT_ROBOTO_32) {
        outData = Roboto_Black_32;
        outSize = sizeof(Roboto_Black_32);
    } else {
        outData = Roboto_Black_20;
        outSize = sizeof(Roboto_Black_20);
    }
}

inline void measureText(HalFont font, const char *text, int32_t &outW, int32_t &outH) {
    outW = 0;
    outH = 0;
    if (!text || !text[0]) return;
    if (font == HAL_FONT_12x16) {
        outW = static_cast<int32_t>(std::strlen(text)) * 12;
        outH = 16;
        return;
    }
    const uint8_t *fontData = nullptr;
    size_t fontSize = 0;
    getBbFontBlob(font, fontData, fontSize);
    const BB_FONT_SMALL *bb = reinterpret_cast<const BB_FONT_SMALL *>(fontData);
    int32_t cx = 0, minY = 4000, maxY = 0;
    for (const char *p = text; *p; p++) {
        const uint8_t c = static_cast<uint8_t>(*p);
        if (c < bb->first || c > bb->last) continue;
        const BB_GLYPH_SMALL &g = bb->glyphs[c - bb->first];
        cx += g.xAdvance;
        if (g.yOffset < minY) minY = g.yOffset;
        if (g.height + g.yOffset > maxY) maxY = g.height + g.yOffset;
    }
    outW = cx;
    outH = (maxY >= minY) ? (maxY - minY + 1) : 0;
}

inline void drawString12x16(DisplayHal *hal, const char *text, int32_t x, int32_t y, uint8_t fg, uint8_t bg) {
    for (const char *p = text; *p; p++, x += 12) {
        uint8_t ch = static_cast<uint8_t>(*p);
        if (ch < 32 || ch > 126) ch = '?';
        const uint8_t *glyph = EMU_FONT_5X7[ch - 32];
        for (int col = 0; col < 5; col++) {
            const uint8_t bits = glyph[col];
            for (int row = 0; row < 7; row++) {
                const bool on = ((bits >> row) & 1) != 0;
                if (on) hal->fillRect(x + col * 2, y + row * 2, 2, 2, fg);
                else if (bg != HAL_COLOR_TRANSPARENT) hal->fillRect(x + col * 2, y + row * 2, 2, 2, bg);
            }
        }
        if (bg != HAL_COLOR_TRANSPARENT) {
            hal->fillRect(x + 10, y, 2, 16, bg);
            hal->fillRect(x, y + 14, 12, 2, bg);
        }
    }
}

inline void drawStringBbFont(DisplayHal *hal, HalFont font, const char *text, int32_t x, int32_t y, uint8_t fg, uint8_t bg) {
    const uint8_t *fontData = nullptr;
    size_t fontSize = 0;
    getBbFontBlob(font, fontData, fontSize);
    const BB_FONT_SMALL *bb = reinterpret_cast<const BB_FONT_SMALL *>(fontData);
    const size_t glyphCount = static_cast<size_t>(bb->last - bb->first + 1);
    const uint8_t *bitsBase = fontData + sizeof(BB_FONT_SMALL) + glyphCount * sizeof(BB_GLYPH_SMALL);
    const size_t bitsTotal = fontSize - static_cast<size_t>(bitsBase - fontData);
    G5DECIMAGE dec;
    uint8_t lineBuf[64];

    for (const char *p = text; *p; p++) {
        const uint8_t c = static_cast<uint8_t>(*p);
        if (c < bb->first || c > bb->last) continue;
        const size_t idx = static_cast<size_t>(c - bb->first);
        const BB_GLYPH_SMALL &g = bb->glyphs[idx];
        if (g.width > 1 && g.height > 0 && g.bitmapOffset < bitsTotal) {
            size_t compSize = (idx + 1 < glyphCount)
                                  ? static_cast<size_t>(bb->glyphs[idx + 1].bitmapOffset - g.bitmapOffset)
                                  : (bitsTotal - g.bitmapOffset);
            if (compSize > bitsTotal - g.bitmapOffset) compSize = bitsTotal - g.bitmapOffset;
            if (g5_decode_init(&dec, g.width, g.height, const_cast<uint8_t *>(bitsBase + g.bitmapOffset),
                               static_cast<int>(compSize)) == G5_SUCCESS) {
                const int32_t dy = y + g.yOffset;
                for (int row = 0; row < g.height; row++) {
                    std::memset(lineBuf, 0, sizeof(lineBuf));
                    g5_decode_line(&dec, lineBuf);
                    for (int col = 0; col < g.width; col++) {
                        const bool on = ((lineBuf[col >> 3] & (0x80 >> (col & 7))) != 0);
                        if (on) hal->drawPixel(x + g.xOffset + col, dy + row, fg);
                        else if (bg != HAL_COLOR_TRANSPARENT) hal->drawPixel(x + g.xOffset + col, dy + row, bg);
                    }
                }
            }
        }
        x += g.xAdvance;
    }
}

}  // namespace emu_fonts
