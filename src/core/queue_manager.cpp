#include "queue_manager.h"
#include "../config/app_config.h"
#include "../storage/storage_adapter.h"

QueueManager Queue;

QueueManager::QueueManager() : _activeIndex(0), _nextIdSeq(1) {}

bool QueueManager::begin() {
    _activeIndex = Storage.loadActiveIndex();
    if (!load()) {
        Serial.println("[QUEUE] Creating default sample library & queue...");
        createDefaultQueue();
        save();
    }
    clampActiveIndex();
    return true;
}

String QueueManager::generateId(const char *prefix) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%s%lu_%lu", prefix,
             static_cast<unsigned long>(millis()), static_cast<unsigned long>(_nextIdSeq++));
    return String(buf);
}

int QueueManager::findLibraryIndex(const String &id) const {
    for (size_t i = 0; i < _library.size(); i++) {
        if (_library[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

int QueueManager::findPlaylistIndex(const String &id) const {
    for (size_t i = 0; i < _playlists.size(); i++) {
        if (_playlists[i].id == id) return static_cast<int>(i);
    }
    return -1;
}

const BarcodeItem *QueueManager::findLibraryItem(const String &id) const {
    const int idx = findLibraryIndex(id);
    return (idx >= 0) ? &_library[static_cast<size_t>(idx)] : nullptr;
}

void QueueManager::clampActiveIndex() {
    if (_queueIds.empty() || _activeIndex < 0 || _activeIndex >= static_cast<int>(_queueIds.size())) {
        _activeIndex = 0;
    }
}

void QueueManager::pruneDanglingIds() {
    for (size_t i = _queueIds.size(); i > 0; i--) {
        if (findLibraryIndex(_queueIds[i - 1]) < 0) {
            _queueIds.erase(_queueIds.begin() + static_cast<ptrdiff_t>(i - 1));
        }
    }
    for (auto &pl : _playlists) {
        for (size_t i = pl.itemIds.size(); i > 0; i--) {
            if (findLibraryIndex(pl.itemIds[i - 1]) < 0) {
                pl.itemIds.erase(pl.itemIds.begin() + static_cast<ptrdiff_t>(i - 1));
            }
        }
    }
    if (_activePlaylistId.length() > 0 && findPlaylistIndex(_activePlaylistId) < 0) {
        _activePlaylistId = "";
    }
    pruneOrphanedHiddenItems();
    clampActiveIndex();
}

size_t QueueManager::count() const { return _queueIds.size(); }
int QueueManager::getActiveIndex() const { return _activeIndex; }

void QueueManager::setActiveIndex(int index) {
    if (_queueIds.empty()) { _activeIndex = 0; return; }
    const int n = static_cast<int>(_queueIds.size());
    _activeIndex = (index < 0) ? (n - 1) : ((index >= n) ? 0 : index);
    Storage.saveActiveIndex(_activeIndex);
}

BarcodeItem QueueManager::getCurrent() const {
    if (_queueIds.empty()) return {"0", "Queue Empty", "EMPTY", "code128", "", 0, true};
    const size_t idx = (_activeIndex >= 0 && _activeIndex < static_cast<int>(_queueIds.size()))
                           ? static_cast<size_t>(_activeIndex) : 0;
    return getItem(idx);
}

BarcodeItem QueueManager::getItem(size_t index) const {
    if (index < _queueIds.size()) {
        const BarcodeItem *found = findLibraryItem(_queueIds[index]);
        if (found) return *found;
    }
    return {"", "", "", "auto", "", 0, true};
}

void QueueManager::next() {
    if (_queueIds.empty()) return;
    _activeIndex = (_activeIndex + 1) % static_cast<int>(_queueIds.size());
    Storage.saveActiveIndex(_activeIndex);
}

void QueueManager::prev() {
    if (_queueIds.empty()) return;
    const int n = static_cast<int>(_queueIds.size());
    _activeIndex = (_activeIndex - 1 + n) % n;
    Storage.saveActiveIndex(_activeIndex);
}

bool QueueManager::add(const BarcodeItem &item) {
    return (item.code.length() > 0) && (upsertLibraryItem(item, true).length() > 0);
}

bool QueueManager::update(size_t index, const BarcodeItem &item) {
    if (index >= _queueIds.size() || item.code.length() == 0) return false;
    const int libIdx = findLibraryIndex(_queueIds[index]);
    if (libIdx < 0) return false;
    BarcodeItem updated = item;
    updated.id = _queueIds[index];
    updated.inLibrary = _library[static_cast<size_t>(libIdx)].inLibrary;
    _library[static_cast<size_t>(libIdx)] = updated;
    return save();
}

bool QueueManager::remove(size_t index) {
    if (index >= _queueIds.size()) return false;
    _queueIds.erase(_queueIds.begin() + static_cast<ptrdiff_t>(index));
    _activePlaylistId = "";
    if (_activeIndex >= static_cast<int>(_queueIds.size())) {
        _activeIndex = max(0, static_cast<int>(_queueIds.size()) - 1);
    }
    pruneOrphanedHiddenItems();
    Storage.saveActiveIndex(_activeIndex);
    return save();
}

bool QueueManager::move(size_t fromIndex, size_t toIndex) {
    if (fromIndex >= _queueIds.size() || toIndex >= _queueIds.size() || fromIndex == toIndex) return false;
    String movedId = _queueIds[fromIndex];
    _queueIds.erase(_queueIds.begin() + static_cast<ptrdiff_t>(fromIndex));
    _queueIds.insert(_queueIds.begin() + static_cast<ptrdiff_t>(toIndex), movedId);

    const int fromI = static_cast<int>(fromIndex), toI = static_cast<int>(toIndex);
    if (_activeIndex == fromI) _activeIndex = toI;
    else if (fromI < _activeIndex && _activeIndex <= toI) _activeIndex--;
    else if (toI <= _activeIndex && _activeIndex < fromI) _activeIndex++;
    _activePlaylistId = "";
    Storage.saveActiveIndex(_activeIndex);
    return save();
}

bool QueueManager::addToQueueById(const String &id) {
    if (findLibraryIndex(id) < 0) return false;
    _queueIds.push_back(id);
    _activePlaylistId = "";
    return save();
}

bool QueueManager::clearQueue() {
    _queueIds.clear();
    _activePlaylistId = "";
    _activeIndex = 0;
    pruneOrphanedHiddenItems();
    Storage.saveActiveIndex(0);
    return save();
}

int32_t QueueManager::adjustCurrentCount(int delta) {
    if (_queueIds.empty()) return 0;
    const size_t idx = (_activeIndex >= 0 && _activeIndex < static_cast<int>(_queueIds.size()))
                           ? static_cast<size_t>(_activeIndex) : 0;
    const int libIdx = findLibraryIndex(_queueIds[idx]);
    if (libIdx < 0) return 0;
    int32_t nextVal = max<int32_t>(0, _library[static_cast<size_t>(libIdx)].count + delta);
    _library[static_cast<size_t>(libIdx)].count = nextVal;
    save();
    return nextVal;
}

bool QueueManager::setItemCount(const String &id, int32_t newCount) {
    const int libIdx = findLibraryIndex(id);
    if (libIdx < 0) return false;
    _library[static_cast<size_t>(libIdx)].count = max<int32_t>(0, newCount);
    return save();
}

bool QueueManager::resetAllCounts() {
    for (auto &item : _library) {
        item.count = 0;
    }
    return save();
}

void QueueManager::createDefaultQueue() {
    _library.clear();
    _playlists.clear();
    _queueIds.clear();
    _activePlaylistId = "";
    for (size_t i = 0; i < DEFAULT_BARCODE_COUNT; i++) {
        BarcodeItem item = {DEFAULT_BARCODES[i].id, DEFAULT_BARCODES[i].title,
                            DEFAULT_BARCODES[i].code, DEFAULT_BARCODES[i].type,
                            DEFAULT_BARCODES[i].notes, 0, true};
        _library.push_back(item);
        _queueIds.push_back(item.id);
    }
    _activeIndex = 0;
}

bool QueueManager::save() { return Storage.writeQueueJson(exportJson()); }

bool QueueManager::load() {
    String jsonStr;
    if (!Storage.readQueueJson(jsonStr) || !parseJson(jsonStr, false)) return false;
    Serial.printf("[QUEUE] Loaded %u items, %u playlists, %u queued from %s\n",
                  static_cast<unsigned int>(_library.size()),
                  static_cast<unsigned int>(_playlists.size()),
                  static_cast<unsigned int>(_queueIds.size()),
                  isSDCard() ? "SD Card" : "LittleFS");
    return true;
}

bool QueueManager::importJson(const String &jsonStr, bool merge) {
    if (!parseJson(jsonStr, merge)) return false;
    if (!merge) {
        _activeIndex = 0;
        Storage.saveActiveIndex(_activeIndex);
    } else {
        clampActiveIndex();
    }
    return save();
}

bool QueueManager::isSDCard() const { return Storage.isSDCard(); }
