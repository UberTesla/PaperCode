#include "display_manager.h"
#include "display_internal.h"
#include "editor_controller.h"
#include "../config/ui_config.h"

namespace {

void drawEdBtn(FASTEPD *epd, int32_t x, int32_t y, int32_t w, int32_t h, const String &txt, bool inverted) {
    if (inverted) epd->fillRect(x, y, w, h, BBEP_BLACK);
    else {
        epd->fillRect(x, y, w, h, BBEP_WHITE);
        epd->drawRect(x, y, w, h, BBEP_BLACK);
    }
    epd->setFont(FONT_12x16);
    BB_RECT rect = {0, 0, 0, 0};
    epd->getStringBox(txt.c_str(), &rect);
    int32_t tx = x + (w - rect.w) / 2;
    if (tx < x + 4) tx = x + 4;
    epd->setTextColor(inverted ? BBEP_WHITE : BBEP_BLACK, BBEP_TRANSPARENT);
    epd->drawString(txt.c_str(), tx, y + (h - 16) / 2);
}

void drawFieldRow(FASTEPD *epd, int32_t y, const String &label, const String &val, const String &action) {
    epd->drawRect(20, y, DISPLAY_WIDTH - 40, 70, BBEP_BLACK);
    epd->setFont(FONT_12x16);
    epd->setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);
    String txt = label + ": " + (val.length() > 0 ? val : "(empty)");
    if (txt.length() > 54) txt = txt.substring(0, 51) + "...";
    epd->drawString(txt.c_str(), 36, y + 27);
    if (action.length() > 0) {
        drawEdBtn(epd, 720, y + 11, 204, 48, action, false);
    }
}

int findInPlaylist(const BarcodePlaylist &pl, const String &id) {
    for (size_t i = 0; i < pl.itemIds.size(); i++) {
        if (pl.itemIds[i] == id) return static_cast<int>(i) + 1;
    }
    return 0;
}

}  // namespace

void DisplayManager::showEditor(const EditorViewState &view) {
    if (!_initialized) return;
    FASTEPD *epd = displayGetEpd();
    epd->fillScreen(BBEP_WHITE);

    epd->fillRect(0, 0, DISPLAY_WIDTH, UI_KB_HEADER_H, BBEP_BLACK);
    if (view.mode == ED_BARCODE) {
        drawCenteredText(view.isNew ? "NEW BARCODE" : "EDIT BARCODE", 18, 20, DISPLAY_WIDTH - 20, false, BBEP_WHITE);
        drawFieldRow(epd, 66, "Title", view.item.title, "Edit");
        drawFieldRow(epd, 146, "Code*", view.item.code, "Edit");
        drawFieldRow(epd, 226, "Format", view.item.type, "Cycle");
        drawFieldRow(epd, 306, "Notes", view.item.notes, "Edit");
        drawFieldRow(epd, 386, "Counter", String(view.item.count), "Reset 0");

        drawEdBtn(epd, 20, UI_KB_FOOT_Y, 280, UI_KB_FOOT_H, "Cancel", false);
        drawEdBtn(epd, 320, UI_KB_FOOT_Y, 300, UI_KB_FOOT_H, "Save", true);
        drawEdBtn(epd, 640, UI_KB_FOOT_Y, 300, UI_KB_FOOT_H, "Save + Queue", true);
    } else {
        drawCenteredText(view.isNew ? "NEW PLAYLIST" : "EDIT PLAYLIST", 18, 20, DISPLAY_WIDTH - 20, false, BBEP_WHITE);
        drawFieldRow(epd, 64, "Name", view.playlist.name, "Rename");

        const size_t perPage = 4;
        const size_t totalPages = max<size_t>(1, (view.pool.size() + perPage - 1) / perPage);
        for (size_t r = 0; r < perPage; r++) {
            const size_t idx = view.page * perPage + r;
            if (idx >= view.pool.size()) break;
            const BarcodeItem &it = view.pool[idx];
            const int32_t ry = 138 + static_cast<int32_t>(r) * 80;
            const int order = findInPlaylist(view.playlist, it.id);
            epd->drawRect(20, ry, DISPLAY_WIDTH - 40, 74, BBEP_BLACK);
            if (order > 0) epd->fillRect(22, ry + 2, 10, 70, BBEP_BLACK);

            String line = (order > 0 ? ("[#" + String(order) + "] ") : "[  ] ") + it.title;
            if (line.length() > 58) line = line.substring(0, 55) + "...";
            epd->setFont(FONT_12x16);
            epd->setTextColor(BBEP_BLACK, BBEP_TRANSPARENT);
            epd->drawString(line.c_str(), 44, ry + 14);

            String sub = it.code + (it.inLibrary ? "" : " (hidden)");
            if (sub.length() > 58) sub = sub.substring(0, 55) + "...";
            epd->drawString(sub.c_str(), 44, ry + 44);
        }

        char pgLbl[20];
        snprintf(pgLbl, sizeof(pgLbl), "< %u/%u", static_cast<unsigned int>(view.page + 1),
                 static_cast<unsigned int>(totalPages));
        drawEdBtn(epd, 20, UI_KB_FOOT_Y, 210, UI_KB_FOOT_H, pgLbl, false);
        drawEdBtn(epd, 245, UI_KB_FOOT_Y, 220, UI_KB_FOOT_H, "Cancel", false);
        drawEdBtn(epd, 480, UI_KB_FOOT_Y, 230, UI_KB_FOOT_H, "Save", true);
        drawEdBtn(epd, 725, UI_KB_FOOT_Y, 215, UI_KB_FOOT_H, "Page >", false);
    }

    updateScreen();
}
