#include "editor_controller.h"
#include "../config/app_config.h"
#include "../config/ui_config.h"

EditorController Editor;

EditorController::EditorController() : _mode(ED_MODE_NONE), _activeField(EF_NONE), _isNew(true), _page(0) {}

void EditorController::openNewBarcode() {
    _mode = ED_BARCODE;
    _activeField = EF_NONE;
    _isNew = true;
    _item = {"", "", "", "auto", "", 0, true};
}

void EditorController::openEditBarcode(const String &id) {
    const BarcodeItem *found = Queue.findLibraryItem(id);
    if (!found) { openNewBarcode(); return; }
    _mode = ED_BARCODE;
    _activeField = EF_NONE;
    _isNew = false;
    _item = *found;
}

void EditorController::buildPlaylistPool() {
    _pool = Queue.getVisibleLibrary();
    for (const auto &pid : _playlist.itemIds) {
        bool inPool = false;
        for (const auto &p : _pool) {
            if (p.id == pid) { inPool = true; break; }
        }
        if (!inPool) {
            const BarcodeItem *hidden = Queue.findLibraryItem(pid);
            if (hidden) _pool.push_back(*hidden);
        }
    }
}

void EditorController::openNewPlaylist() {
    _mode = ED_PLAYLIST;
    _activeField = EF_NONE;
    _isNew = true;
    _page = 0;
    _playlist = {"", "Playlist " + String(Queue.getPlaylists().size() + 1), {}};
    buildPlaylistPool();
}

void EditorController::openEditPlaylist(const String &id) {
    for (const auto &pl : Queue.getPlaylists()) {
        if (pl.id == id) {
            _mode = ED_PLAYLIST;
            _activeField = EF_NONE;
            _isNew = false;
            _page = 0;
            _playlist = pl;
            buildPlaylistPool();
            return;
        }
    }
    openNewPlaylist();
}

EditorViewState EditorController::buildViewState() const {
    return {_mode, _isNew, _item, _playlist, _pool, _page};
}

String EditorController::getKeyboardPrompt() const {
    switch (_activeField) {
        case EF_TITLE:   return "Barcode Title";
        case EF_CODE:    return "Barcode Value / Payload";
        case EF_NOTES:   return "Notes / Subtitle";
        case EF_PL_NAME: return "Playlist Name";
        default:         return "Edit Text";
    }
}

String EditorController::getKeyboardInitialValue() const {
    switch (_activeField) {
        case EF_TITLE:   return _item.title;
        case EF_CODE:    return _item.code;
        case EF_NOTES:   return _item.notes;
        case EF_PL_NAME: return _playlist.name;
        default:         return "";
    }
}

size_t EditorController::getKeyboardMaxLen() const {
    return (_activeField == EF_CODE) ? EDITOR_CODE_MAX_LEN : EDITOR_TEXT_MAX_LEN;
}

void EditorController::applyKeyboardValue(const String &val) {
    String clean = val;
    clean.trim();
    if (_activeField == EF_TITLE) _item.title = clean;
    else if (_activeField == EF_CODE) _item.code = clean;
    else if (_activeField == EF_NOTES) _item.notes = clean;
    else if (_activeField == EF_PL_NAME && clean.length() > 0) _playlist.name = clean;
    _activeField = EF_NONE;
}

void EditorController::togglePlaylistItem(const String &id) {
    for (size_t i = 0; i < _playlist.itemIds.size(); i++) {
        if (_playlist.itemIds[i] == id) {
            _playlist.itemIds.erase(_playlist.itemIds.begin() + static_cast<ptrdiff_t>(i));
            return;
        }
    }
    _playlist.itemIds.push_back(id);
}

EditorResult EditorController::handleTap(int16_t px, int16_t py) {
    if (_mode == ED_BARCODE) return handleBarcodeTap(px, py);
    if (_mode == ED_PLAYLIST) return handlePlaylistTap(px, py);
    return ED_CANCEL;
}

EditorResult EditorController::handleBarcodeTap(int16_t px, int16_t py) {
    if (py >= UI_KB_FOOT_Y) {
        if (px < 310) return ED_CANCEL;
        if (_item.code.length() == 0) { _activeField = EF_CODE; return ED_OPEN_KEYBOARD; }
        const bool addQ = (px >= 630);
        Queue.upsertLibraryItem(_item, addQ);
        return ED_DONE;
    }

    const int row = (py - 66) / 80;
    if (row == 0) { _activeField = EF_TITLE; return ED_OPEN_KEYBOARD; }
    if (row == 1) { _activeField = EF_CODE; return ED_OPEN_KEYBOARD; }
    if (row == 2) {
        if (_item.type == "auto") _item.type = "code128";
        else if (_item.type == "code128") _item.type = "qr";
        else _item.type = "auto";
        return ED_STAY;
    }
    if (row == 3) { _activeField = EF_NOTES; return ED_OPEN_KEYBOARD; }
    if (row == 4 && px >= 700) { _item.count = 0; return ED_STAY; }
    return ED_STAY;
}

EditorResult EditorController::handlePlaylistTap(int16_t px, int16_t py) {
    const size_t perPage = 4;
    const size_t totalPages = max<size_t>(1, (_pool.size() + perPage - 1) / perPage);

    if (py >= UI_KB_FOOT_Y) {
        if (px < 238) {
            if (_page > 0) { _page--; return ED_STAY; }
            return ED_NONE;
        }
        if (px < 475) return ED_CANCEL;
        if (px < 720) { Queue.upsertPlaylist(_playlist); return ED_DONE; }
        if ((_page + 1) < totalPages) { _page++; return ED_STAY; }
        return ED_NONE;
    }

    if (py >= 64 && py <= 128) {
        _activeField = EF_PL_NAME;
        return ED_OPEN_KEYBOARD;
    }

    const int row = (py - 138) / 80;
    const size_t idx = _page * perPage + static_cast<size_t>(row);
    if (row >= 0 && row < static_cast<int>(perPage) && idx < _pool.size()) {
        togglePlaylistItem(_pool[idx].id);
    }
    return ED_STAY;
}
