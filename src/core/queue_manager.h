#pragma once

#include <Arduino.h>
#include <vector>
#include "barcode_engine.h"

struct BarcodeItem {
    String id;
    String title;
    String code;
    String type;   // "auto", "code128", "qr"
    String notes;
    int32_t count;
    bool inLibrary;

    BarcodeItem() : count(0), inLibrary(true) {}
    BarcodeItem(const String &id_, const String &title_, const String &code_,
                const String &type_, const String &notes_,
                int32_t count_ = 0, bool inLibrary_ = true)
        : id(id_), title(title_), code(code_), type(type_),
          notes(notes_), count(count_), inLibrary(inLibrary_) {}

    BarcodeFormat getFormat() const {
        return BarcodeEngine::parseFormat(type);
    }
};

struct BarcodePlaylist {
    String id;
    String name;
    std::vector<String> itemIds;
};

class QueueManager {
public:
    QueueManager();
    bool begin();

    // Active Queue API
    size_t count() const;
    int getActiveIndex() const;
    void setActiveIndex(int index);

    BarcodeItem getCurrent() const;
    BarcodeItem getItem(size_t index) const;

    void next();
    void prev();

    bool add(const BarcodeItem &item);
    bool update(size_t index, const BarcodeItem &item);
    bool remove(size_t index);
    bool move(size_t fromIndex, size_t toIndex);

    bool addToQueueById(const String &id);
    bool clearQueue();
    const std::vector<String> &getQueueIds() const { return _queueIds; }

    // Per-Barcode Counter API
    int32_t adjustCurrentCount(int delta);
    bool setItemCount(const String &id, int32_t newCount);
    bool resetAllCounts();

    // Library API
    const std::vector<BarcodeItem> &getLibrary() const { return _library; }
    std::vector<BarcodeItem> getVisibleLibrary() const;
    const BarcodeItem *findLibraryItem(const String &id) const;
    String upsertLibraryItem(const BarcodeItem &item, bool appendToQueue = false);
    bool deleteLibraryItem(const String &id);

    // Playlists API
    const std::vector<BarcodePlaylist> &getPlaylists() const { return _playlists; }
    String getActivePlaylistId() const { return _activePlaylistId; }
    String getActivePlaylistName() const;
    String upsertPlaylist(const BarcodePlaylist &playlist);
    bool deletePlaylist(const String &id);
    bool loadPlaylistToQueue(const String &id, bool append = false);

    // Persistence & Serialization
    bool save();
    bool load();
    String exportJson() const;
    bool importJson(const String &jsonStr, bool merge = false);
    bool isSDCard() const;

private:
    std::vector<BarcodeItem> _library;
    std::vector<BarcodePlaylist> _playlists;
    std::vector<String> _queueIds;
    String _activePlaylistId;
    int _activeIndex;
    uint32_t _nextIdSeq;

    String generateId(const char *prefix);
    int findLibraryIndex(const String &id) const;
    int findPlaylistIndex(const String &id) const;
    bool isReferencedByAnyPlaylist(const String &id) const;
    bool isInQueue(const String &id) const;
    void pruneOrphanedHiddenItems();
    void pruneDanglingIds();
    void clampActiveIndex();
    void createDefaultQueue();
    bool parseJson(const String &jsonStr, bool merge = false);
};

extern QueueManager Queue;
