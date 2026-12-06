#include "queue_manager.h"
#include "../storage/storage_adapter.h"

bool QueueManager::isReferencedByAnyPlaylist(const String &id) const {
    for (const auto &pl : _playlists) {
        for (const auto &pid : pl.itemIds) {
            if (pid == id) return true;
        }
    }
    return false;
}

bool QueueManager::isInQueue(const String &id) const {
    for (const auto &qid : _queueIds) {
        if (qid == id) return true;
    }
    return false;
}

void QueueManager::pruneOrphanedHiddenItems() {
    for (size_t i = _library.size(); i > 0; i--) {
        const BarcodeItem &it = _library[i - 1];
        if (!it.inLibrary && !isReferencedByAnyPlaylist(it.id) && !isInQueue(it.id)) {
            _library.erase(_library.begin() + static_cast<ptrdiff_t>(i - 1));
        }
    }
}

std::vector<BarcodeItem> QueueManager::getVisibleLibrary() const {
    std::vector<BarcodeItem> out;
    for (const auto &it : _library) {
        if (it.inLibrary) out.push_back(it);
    }
    return out;
}

String QueueManager::upsertLibraryItem(const BarcodeItem &item, bool appendToQueue) {
    if (item.code.length() == 0) return "";
    BarcodeItem entry = item;
    if (entry.title.length() == 0) entry.title = "Barcode";
    if (entry.type.length() == 0) entry.type = "auto";
    entry.count = max<int32_t>(0, entry.count);
    entry.inLibrary = true;

    int libIdx = (entry.id.length() > 0) ? findLibraryIndex(entry.id) : -1;
    if (libIdx >= 0) {
        _library[static_cast<size_t>(libIdx)] = entry;
    } else {
        if (entry.id.length() == 0) entry.id = generateId("b");
        _library.push_back(entry);
    }

    if (appendToQueue) {
        _queueIds.push_back(entry.id);
        _activePlaylistId = "";
    }
    return save() ? entry.id : "";
}

bool QueueManager::deleteLibraryItem(const String &id) {
    const int libIdx = findLibraryIndex(id);
    if (libIdx < 0) return false;

    for (size_t i = _queueIds.size(); i > 0; i--) {
        if (_queueIds[i - 1] == id) {
            _queueIds.erase(_queueIds.begin() + static_cast<ptrdiff_t>(i - 1));
        }
    }
    if (isReferencedByAnyPlaylist(id)) {
        _library[static_cast<size_t>(libIdx)].inLibrary = false;
    } else {
        _library.erase(_library.begin() + static_cast<ptrdiff_t>(libIdx));
    }
    clampActiveIndex();
    Storage.saveActiveIndex(_activeIndex);
    return save();
}

String QueueManager::getActivePlaylistName() const {
    if (_activePlaylistId.length() == 0) return "";
    const int idx = findPlaylistIndex(_activePlaylistId);
    return (idx >= 0) ? _playlists[static_cast<size_t>(idx)].name : "";
}

String QueueManager::upsertPlaylist(const BarcodePlaylist &playlist) {
    if (playlist.name.length() == 0) return "";
    BarcodePlaylist clean;
    clean.id = (playlist.id.length() > 0) ? playlist.id : generateId("p");
    clean.name = playlist.name;
    for (const auto &itemId : playlist.itemIds) {
        if (findLibraryIndex(itemId) >= 0) clean.itemIds.push_back(itemId);
    }

    const int idx = findPlaylistIndex(clean.id);
    if (idx >= 0) _playlists[static_cast<size_t>(idx)] = clean;
    else _playlists.push_back(clean);
    pruneOrphanedHiddenItems();
    return save() ? clean.id : "";
}

bool QueueManager::deletePlaylist(const String &id) {
    const int idx = findPlaylistIndex(id);
    if (idx < 0) return false;
    _playlists.erase(_playlists.begin() + static_cast<ptrdiff_t>(idx));
    if (_activePlaylistId == id) _activePlaylistId = "";
    pruneOrphanedHiddenItems();
    return save();
}

bool QueueManager::loadPlaylistToQueue(const String &id, bool append) {
    const int idx = findPlaylistIndex(id);
    if (idx < 0) return false;
    const BarcodePlaylist &pl = _playlists[static_cast<size_t>(idx)];
    if (!append) {
        _queueIds.clear();
        _activeIndex = 0;
        _activePlaylistId = pl.id;
    } else {
        _activePlaylistId = "";
    }
    for (const auto &itemId : pl.itemIds) {
        if (findLibraryIndex(itemId) >= 0) _queueIds.push_back(itemId);
    }
    clampActiveIndex();
    Storage.saveActiveIndex(_activeIndex);
    return save();
}
