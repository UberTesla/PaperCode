#pragma once

#include <Arduino.h>
#include <vector>
#include "../core/queue_manager.h"

enum EditorMode {
    ED_MODE_NONE = 0,
    ED_BARCODE,
    ED_PLAYLIST
};

enum EditorField {
    EF_NONE = 0,
    EF_TITLE,
    EF_CODE,
    EF_NOTES,
    EF_PL_NAME
};

enum EditorResult {
    ED_NONE = 0,
    ED_STAY,
    ED_OPEN_KEYBOARD,
    ED_DONE,
    ED_CANCEL
};

struct EditorViewState {
    EditorMode mode;
    bool isNew;
    BarcodeItem item;
    BarcodePlaylist playlist;
    std::vector<BarcodeItem> pool;
    size_t page;
};

class EditorController {
public:
    EditorController();
    void openNewBarcode();
    void openEditBarcode(const String &id);
    void openNewPlaylist();
    void openEditPlaylist(const String &id);

    EditorResult handleTap(int16_t px, int16_t py);
    EditorViewState buildViewState() const;

    String getKeyboardPrompt() const;
    String getKeyboardInitialValue() const;
    size_t getKeyboardMaxLen() const;
    void applyKeyboardValue(const String &val);

private:
    EditorMode _mode;
    EditorField _activeField;
    bool _isNew;
    BarcodeItem _item;
    BarcodePlaylist _playlist;
    std::vector<BarcodeItem> _pool;
    size_t _page;

    void buildPlaylistPool();
    EditorResult handleBarcodeTap(int16_t px, int16_t py);
    EditorResult handlePlaylistTap(int16_t px, int16_t py);
    void togglePlaylistItem(const String &id);
};

extern EditorController Editor;
