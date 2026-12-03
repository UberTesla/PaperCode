#pragma once

#include <Arduino.h>

enum BarcodeFormat {
    BARCODE_AUTO = 0,
    BARCODE_CODE128,
    BARCODE_QR
};

// Pure drawing callback: (x, y, w, h, black, ctx)
using RectDrawFn = void (*)(int32_t x, int32_t y, int32_t w, int32_t h, bool black, void *ctx);

class BarcodeEngine {
public:
    static BarcodeFormat parseFormat(const String &formatStr);
    static String formatToString(BarcodeFormat format);
    static BarcodeFormat detectFormat(const String &data);

    // Draws a barcode (1D Code 128 or 2D QR Code) centered inside specified bounding box
    static bool renderBarcode(
        const String &data,
        BarcodeFormat format,
        int32_t boxX, int32_t boxY, int32_t boxW, int32_t boxH,
        RectDrawFn drawRect,
        void *ctx
    );

    // Code 128 1D Barcode Renderer
    static bool renderCode128(
        const String &data,
        int32_t boxX, int32_t boxY, int32_t boxW, int32_t boxH,
        RectDrawFn drawRect,
        void *ctx
    );

    // QR Code 2D Barcode Renderer
    static bool renderQRCode(
        const String &data,
        int32_t boxX, int32_t boxY, int32_t boxW, int32_t boxH,
        RectDrawFn drawRect,
        void *ctx
    );
};
