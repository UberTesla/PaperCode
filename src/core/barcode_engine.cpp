#include "barcode_engine.h"
#include "../config/app_config.h"
#include "../config/code128_table.h"
#include <qrcode.h>
#include <vector>

BarcodeFormat BarcodeEngine::parseFormat(const String &formatStr) {
    String lower = formatStr;
    lower.toLowerCase();
    if (lower == "code128" || lower == "1d" || lower == "barcode") {
        return BARCODE_CODE128;
    } else if (lower == "qr" || lower == "qrcode" || lower == "2d") {
        return BARCODE_QR;
    }
    return BARCODE_AUTO;
}

String BarcodeEngine::formatToString(BarcodeFormat format) {
    switch (format) {
        case BARCODE_CODE128: return "code128";
        case BARCODE_QR: return "qr";
        default: return "auto";
    }
}

BarcodeFormat BarcodeEngine::detectFormat(const String &data) {
    if (data.startsWith("http://") || data.startsWith("https://") ||
        data.startsWith("WIFI:") || data.startsWith("BEGIN:VCARD") ||
        data.indexOf('\n') >= 0 || data.length() > 32) {
        return BARCODE_QR;
    }
    return BARCODE_CODE128;
}

bool BarcodeEngine::renderBarcode(
    const String &data,
    BarcodeFormat format,
    int32_t boxX, int32_t boxY, int32_t boxW, int32_t boxH,
    RectDrawFn drawRect,
    void *ctx
) {
    BarcodeFormat actual = (format == BARCODE_AUTO) ? detectFormat(data) : format;
    if (actual == BARCODE_QR) {
        return renderQRCode(data, boxX, boxY, boxW, boxH, drawRect, ctx);
    }
    return renderCode128(data, boxX, boxY, boxW, boxH, drawRect, ctx);
}

bool BarcodeEngine::renderCode128(
    const String &data,
    int32_t boxX, int32_t boxY, int32_t boxW, int32_t boxH,
    RectDrawFn drawRect,
    void *ctx
) {
    if (data.length() == 0 || !drawRect) return false;

    const size_t len = data.length();
    std::vector<uint8_t> symbols;
    symbols.reserve(len + 3);

    // Code 128 Start B
    symbols.push_back(104);

    uint32_t checksum = 104;
    for (size_t i = 0; i < len; i++) {
        char c = data.charAt(i);
        if (c < 32 || c > 126) c = ' ';
        uint8_t val = static_cast<uint8_t>(c - 32);
        symbols.push_back(val);
        checksum += static_cast<uint32_t>(i + 1) * val;
    }

    symbols.push_back(static_cast<uint8_t>(checksum % 103));
    symbols.push_back(106); // Stop

    const int totalModules = (static_cast<int>(symbols.size()) - 1) * 11 + 13;
    const int quietZone = 20;
    int availableWidth = boxW - 2 * quietZone;
    if (availableWidth <= 0) availableWidth = boxW;

    int moduleWidth = availableWidth / totalModules;
    if (moduleWidth < 1) moduleWidth = 1;
    if (moduleWidth > 7) moduleWidth = 7;

    const int renderedWidth = totalModules * moduleWidth;
    const int startX = boxX + (boxW - renderedWidth) / 2;
    const int startY = boxY + 10;
    int barHeight = boxH - 20;
    if (barHeight < 50) barHeight = 50;

    // Clear bounding box to white
    drawRect(boxX, boxY, boxW, boxH, false, ctx);

    int curX = startX;
    for (uint8_t sym : symbols) {
        int numElements = (sym == 106) ? 7 : 6;
        for (int e = 0; e < numElements; e++) {
            int pxWidth = CODE128_PATTERNS[sym][e] * moduleWidth;
            if ((e % 2) == 0) {
                drawRect(curX, startY, pxWidth, barHeight, true, ctx);
            }
            curX += pxWidth;
        }
    }

    return true;
}

bool BarcodeEngine::renderQRCode(
    const String &data,
    int32_t boxX, int32_t boxY, int32_t boxW, int32_t boxH,
    RectDrawFn drawRect,
    void *ctx
) {
    if (data.length() == 0 || !drawRect) return false;

    String payload = data;
    if (payload.length() > QR_MAX_PAYLOAD_BYTES) {
        payload = payload.substring(0, QR_MAX_PAYLOAD_BYTES);
    }

    int version = QR_MAX_VERSION;
    const size_t len = payload.length();
    if (len < 14) version = 1;
    else if (len < 26) version = 2;
    else if (len < 42) version = 3;
    else if (len < 62) version = 4;
    else if (len < 84) version = 5;
    else if (len < 106) version = 6;
    else if (len < 122) version = 7;
    else if (len < 152) version = 8;
    else if (len < 180) version = 9;

    QRCode qrcode;
    std::vector<uint8_t> qrcodeData(qrcode_getBufferSize(version));
    qrcode_initText(&qrcode, qrcodeData.data(), version, ECC_LOW, payload.c_str());

    const int qrSize = qrcode.size;
    const int availableSize = min(boxW, boxH) - 20;
    int moduleSize = availableSize / qrSize;
    if (moduleSize < 1) moduleSize = 1;
    if (moduleSize > 12) moduleSize = 12;

    const int totalPixelSize = qrSize * moduleSize;
    const int startX = boxX + (boxW - totalPixelSize) / 2;
    const int startY = boxY + (boxH - totalPixelSize) / 2;

    drawRect(boxX, boxY, boxW, boxH, false, ctx);

    for (int y = 0; y < qrSize; y++) {
        for (int x = 0; x < qrSize; x++) {
            if (qrcode_getModule(&qrcode, x, y)) {
                drawRect(startX + x * moduleSize, startY + y * moduleSize, moduleSize, moduleSize, true, ctx);
            }
        }
    }

    return true;
}
