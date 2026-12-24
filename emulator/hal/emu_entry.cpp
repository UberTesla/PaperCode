#ifdef PAPERCODE_EMULATOR

#include <stdint.h>
#include <string>
#include "io/display_manager.h"
#include "io/power_manager.h"
#include "io/status_context.h"
#include "core/queue_manager.h"
#include "storage/storage_adapter.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#define EMU_EXPORT EMSCRIPTEN_KEEPALIVE
#else
#define EMU_EXPORT
#endif

void setup();
void loop();

void emuSetClockMs(uint32_t ms);
void emuResetClock();
void emuSetS3State(bool pressed);
void emuSetBootState(bool pressed);
void emuSetBatteryState(int32_t pct, bool charging);
int32_t emuGetSleepState();
void emuSetSleepState(int32_t st);
void emuSetWokeByButton(bool woke);
void emuTouchInject(int32_t x, int32_t y, bool pressed);
void emuPushSerialRx(const char *line);
std::string emuPopSerialTx();
const uint8_t *emuCanvasFramebuffer();
uint32_t emuCanvasRefreshSeq();
int32_t emuCanvasLastRefreshKind();
uint32_t emuCanvasFullRefreshCount();
uint32_t emuCanvasPartialRefreshCount();
void emuCanvasDirtyRect(int32_t out4[4]);
void emuReleaseSleepLock();
std::string emuExportStateJson();
void emuImportStateJson(const char *json);

namespace {
std::string gLastTxLine;
std::string gLastStateJson;
}  // namespace

extern "C" {

EMU_EXPORT void emu_init() {
    emuResetClock();
    emuSetSleepState(0);
    emuSetWokeByButton(false);
    emuReleaseSleepLock();
    setup();
}

EMU_EXPORT void emu_reset() {
    emu_init();
}

EMU_EXPORT void emu_tick(uint32_t nowMs) {
    emuSetClockMs(nowMs);
    if (emuGetSleepState() == 0) {
        loop();
    }
}

EMU_EXPORT void emu_touch(int32_t x, int32_t y, int32_t pressed) {
    emuTouchInject(x, y, pressed != 0);
}

EMU_EXPORT void emu_set_s3(int32_t pressed) {
    emuSetS3State(pressed != 0);
}

EMU_EXPORT void emu_set_boot(int32_t pressed) {
    emuSetBootState(pressed != 0);
}

EMU_EXPORT void emu_wake() {
    const int32_t st = emuGetSleepState();
    if (st == 0) return;
    emuReleaseSleepLock();
    emuSetSleepState(0);
    if (st == 1) {
        // main.cpp already called Queue.next() when entering light sleep; just unlock and redraw.
        StatusBarContext ctx = buildStatusBarContext(SYNC_OFF, Storage.loadSleepEnabled(), false);
        Display.showBarcode(Queue.getCurrent(), ctx);
    } else {
        // Deep sleep or reboot restarts firmware with button wake.
        emuSetWokeByButton(st == 2);
        setup();
        emuSetWokeByButton(false);
    }
}

EMU_EXPORT void emu_set_battery(int32_t pct, int32_t charging) {
    emuSetBatteryState(pct, charging != 0);
}

EMU_EXPORT const uint8_t *emu_get_framebuffer() {
    return emuCanvasFramebuffer();
}

EMU_EXPORT uint32_t emu_get_refresh_seq() {
    return emuCanvasRefreshSeq();
}

EMU_EXPORT int32_t emu_get_last_refresh_kind() {
    return emuCanvasLastRefreshKind();
}

EMU_EXPORT uint32_t emu_get_full_refresh_count() {
    return emuCanvasFullRefreshCount();
}

EMU_EXPORT uint32_t emu_get_partial_refresh_count() {
    return emuCanvasPartialRefreshCount();
}

EMU_EXPORT void emu_get_dirty_rect(int32_t *out4) {
    if (!out4) return;
    emuCanvasDirtyRect(out4);
}

EMU_EXPORT int32_t emu_get_frontlight_pct() {
    return static_cast<int32_t>(Power.isBacklightHardwareOff() ? 0 : Power.getFrontlightPercent());
}

EMU_EXPORT int32_t emu_get_sleep_state() {
    return emuGetSleepState();
}

EMU_EXPORT void emu_serial_rx(const char *line) {
    emuPushSerialRx(line);
}

EMU_EXPORT const char *emu_serial_pop_tx() {
    gLastTxLine = emuPopSerialTx();
    return gLastTxLine.c_str();
}

EMU_EXPORT const char *emu_get_storage_json() {
    gLastStateJson = emuExportStateJson();
    return gLastStateJson.c_str();
}

EMU_EXPORT void emu_load_storage_json(const char *json) {
    emuImportStateJson(json);
}

}  // extern "C"

#endif  // PAPERCODE_EMULATOR
