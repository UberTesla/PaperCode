#include <unity.h>
#include <vector>
#include "core/barcode_engine.h"

namespace {

struct DrawnRect {
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
    bool black;
};

struct DrawRecorder {
    std::vector<DrawnRect> rects;
    int blackCount = 0;
    int whiteCount = 0;
};

void recordRect(int32_t x, int32_t y, int32_t w, int32_t h, bool black, void *ctx) {
    DrawRecorder *rec = static_cast<DrawRecorder *>(ctx);
    rec->rects.push_back({x, y, w, h, black});
    if (black) rec->blackCount++;
    else rec->whiteCount++;
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_parse_format() {
    TEST_ASSERT_EQUAL_INT(BARCODE_CODE128, BarcodeEngine::parseFormat("code128"));
    TEST_ASSERT_EQUAL_INT(BARCODE_CODE128, BarcodeEngine::parseFormat("1D"));
    TEST_ASSERT_EQUAL_INT(BARCODE_QR, BarcodeEngine::parseFormat("qr"));
    TEST_ASSERT_EQUAL_INT(BARCODE_QR, BarcodeEngine::parseFormat("QRCode"));
    TEST_ASSERT_EQUAL_INT(BARCODE_AUTO, BarcodeEngine::parseFormat("auto"));
    TEST_ASSERT_EQUAL_INT(BARCODE_AUTO, BarcodeEngine::parseFormat("unknown"));
}

void test_format_to_string() {
    TEST_ASSERT_EQUAL_STRING("code128", BarcodeEngine::formatToString(BARCODE_CODE128).c_str());
    TEST_ASSERT_EQUAL_STRING("qr", BarcodeEngine::formatToString(BARCODE_QR).c_str());
    TEST_ASSERT_EQUAL_STRING("auto", BarcodeEngine::formatToString(BARCODE_AUTO).c_str());
}

void test_detect_format() {
    TEST_ASSERT_EQUAL_INT(BARCODE_CODE128, BarcodeEngine::detectFormat("111894235889"));
    TEST_ASSERT_EQUAL_INT(BARCODE_CODE128, BarcodeEngine::detectFormat("FLIGHT-AA942-GATEB12"));
    TEST_ASSERT_EQUAL_INT(BARCODE_QR, BarcodeEngine::detectFormat("https://github.com/UberTesla/PaperCode"));
    TEST_ASSERT_EQUAL_INT(BARCODE_QR, BarcodeEngine::detectFormat("WIFI:S:Home;T:WPA;P:pass;;"));
    TEST_ASSERT_EQUAL_INT(BARCODE_QR, BarcodeEngine::detectFormat("BEGIN:VCARD\nFN:Alice"));
    TEST_ASSERT_EQUAL_INT(BARCODE_QR, BarcodeEngine::detectFormat("123456789012345678901234567890123"));
}

void test_render_code128_valid_and_empty() {
    DrawRecorder rec;
    TEST_ASSERT_FALSE(BarcodeEngine::renderCode128("", 0, 0, 840, 220, recordRect, &rec));
    TEST_ASSERT_FALSE(BarcodeEngine::renderCode128("12345", 0, 0, 840, 220, nullptr, &rec));

    TEST_ASSERT_TRUE(BarcodeEngine::renderCode128("12345", 60, 130, 840, 220, recordRect, &rec));
    TEST_ASSERT_EQUAL_INT(1, rec.whiteCount);
    TEST_ASSERT_TRUE(rec.blackCount > 10);
    TEST_ASSERT_EQUAL_INT32(60, rec.rects[0].x);
    TEST_ASSERT_EQUAL_INT32(130, rec.rects[0].y);
    TEST_ASSERT_FALSE(rec.rects[0].black);
    for (size_t i = 1; i < rec.rects.size(); i++) {
        TEST_ASSERT_TRUE(rec.rects[i].x >= 60);
        TEST_ASSERT_TRUE(rec.rects[i].x + rec.rects[i].w <= 900);
        TEST_ASSERT_TRUE(rec.rects[i].black);
    }
}

void test_render_qr_and_oversized_payload_guard() {
    DrawRecorder rec;
    TEST_ASSERT_FALSE(BarcodeEngine::renderQRCode("", 0, 0, 264, 264, recordRect, &rec));
    TEST_ASSERT_TRUE(BarcodeEngine::renderQRCode("https://ubertesla.github.io/PaperCode/", 348, 118, 264, 264, recordRect, &rec));
    TEST_ASSERT_EQUAL_INT(1, rec.whiteCount);
    TEST_ASSERT_TRUE(rec.blackCount > 50);

    DrawRecorder longRec;
    String huge;
    for (int i = 0; i < 400; i++) huge += 'A';
    TEST_ASSERT_TRUE(BarcodeEngine::renderQRCode(huge, 0, 0, 264, 264, recordRect, &longRec));
    TEST_ASSERT_TRUE(longRec.blackCount > 100);
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;
    UNITY_BEGIN();
    RUN_TEST(test_parse_format);
    RUN_TEST(test_format_to_string);
    RUN_TEST(test_detect_format);
    RUN_TEST(test_render_code128_valid_and_empty);
    RUN_TEST(test_render_qr_and_oversized_payload_guard);
    return UNITY_END();
}
