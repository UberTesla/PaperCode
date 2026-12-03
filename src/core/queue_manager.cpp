#include "queue_manager.h"
#include "../config/app_config.h"
#include "../storage/storage_adapter.h"
#include <ArduinoJson.h>

QueueManager Queue;

QueueManager::QueueManager() : _activeIndex(0) {}

bool QueueManager::begin() {
    _activeIndex = Storage.loadActiveIndex();

    if (!load()) {
        Serial.println("[QUEUE] No existing queue found. Creating default sample queue...");
        createDefaultQueue();
        save();
    }

    if (_activeIndex < 0 || _activeIndex >= static_cast<int>(_items.size())) {
        _activeIndex = 0;
    }

    return true;
}

size_t QueueManager::count() const {
    return _items.size();
}

int QueueManager::getActiveIndex() const {
    return _activeIndex;
}

void QueueManager::setActiveIndex(int index) {
    if (_items.empty()) {
        _activeIndex = 0;
        return;
    }
    if (index < 0) {
        _activeIndex = static_cast<int>(_items.size()) - 1;
    } else if (index >= static_cast<int>(_items.size())) {
        _activeIndex = 0;
    } else {
        _activeIndex = index;
    }
    Storage.saveActiveIndex(_activeIndex);
}

BarcodeItem QueueManager::getCurrent() const {
    if (_items.empty()) {
        return {"0", "No Barcodes", "EMPTY", "code128", "Add barcodes via Wi-Fi"};
    }
    if (_activeIndex >= 0 && _activeIndex < static_cast<int>(_items.size())) {
        return _items[_activeIndex];
    }
    return _items[0];
}

BarcodeItem QueueManager::getItem(size_t index) const {
    if (index < _items.size()) {
        return _items[index];
    }
    return {"", "", "", "auto", ""};
}

void QueueManager::next() {
    if (_items.empty()) return;
    _activeIndex = (_activeIndex + 1) % static_cast<int>(_items.size());
    Storage.saveActiveIndex(_activeIndex);
}

void QueueManager::prev() {
    if (_items.empty()) return;
    _activeIndex = (_activeIndex - 1 + static_cast<int>(_items.size())) % static_cast<int>(_items.size());
    Storage.saveActiveIndex(_activeIndex);
}

bool QueueManager::add(const BarcodeItem &item) {
    _items.push_back(item);
    return save();
}

bool QueueManager::update(size_t index, const BarcodeItem &item) {
    if (index >= _items.size()) return false;
    _items[index] = item;
    return save();
}

bool QueueManager::remove(size_t index) {
    if (index >= _items.size()) return false;
    _items.erase(_items.begin() + static_cast<ptrdiff_t>(index));
    if (_activeIndex >= static_cast<int>(_items.size())) {
        _activeIndex = max(0, static_cast<int>(_items.size()) - 1);
    }
    Storage.saveActiveIndex(_activeIndex);
    return save();
}

bool QueueManager::move(size_t fromIndex, size_t toIndex) {
    if (fromIndex >= _items.size() || toIndex >= _items.size() || fromIndex == toIndex) {
        return false;
    }
    BarcodeItem item = _items[fromIndex];
    _items.erase(_items.begin() + static_cast<ptrdiff_t>(fromIndex));
    _items.insert(_items.begin() + static_cast<ptrdiff_t>(toIndex), item);
    Storage.saveActiveIndex(_activeIndex);
    return save();
}

void QueueManager::createDefaultQueue() {
    _items.clear();
    for (size_t i = 0; i < DEFAULT_BARCODE_COUNT; i++) {
        _items.push_back({
            DEFAULT_BARCODES[i].id,
            DEFAULT_BARCODES[i].title,
            DEFAULT_BARCODES[i].code,
            DEFAULT_BARCODES[i].type,
            DEFAULT_BARCODES[i].notes
        });
    }
    _activeIndex = 0;
}

bool QueueManager::parseJsonArray(const String &jsonStr) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonStr);
    if (err) {
        Serial.printf("[QUEUE] deserializeJson failed: %s\n", err.f_str());
        return false;
    }

    JsonArray array = doc.as<JsonArray>();
    if (array.isNull() || array.size() == 0) {
        return false;
    }

    _items.clear();
    for (JsonObject obj : array) {
        BarcodeItem item;
        item.id = obj["id"] | String(millis());
        item.title = obj["title"] | "Barcode";
        item.code = obj["code"] | "";
        item.type = obj["type"] | "auto";
        item.notes = obj["notes"] | "";
        if (item.code.length() > 0) {
            _items.push_back(item);
        }
    }

    return !_items.empty();
}

bool QueueManager::save() {
    return Storage.writeQueueJson(exportJson());
}

bool QueueManager::load() {
    String jsonStr;
    if (!Storage.readQueueJson(jsonStr)) {
        return false;
    }
    if (!parseJsonArray(jsonStr)) {
        return false;
    }
    Serial.printf("[QUEUE] Loaded %u barcodes from %s\n",
                  static_cast<unsigned int>(_items.size()),
                  isSDCard() ? "SD Card" : "LittleFS");
    return true;
}

String QueueManager::exportJson() const {
    JsonDocument doc;
    JsonArray array = doc.to<JsonArray>();
    for (const auto &item : _items) {
        JsonObject obj = array.add<JsonObject>();
        obj["id"] = item.id;
        obj["title"] = item.title;
        obj["code"] = item.code;
        obj["type"] = item.type;
        obj["notes"] = item.notes;
    }
    String output;
    serializeJson(doc, output);
    return output;
}

bool QueueManager::importJson(const String &jsonStr) {
    if (!parseJsonArray(jsonStr)) {
        return false;
    }
    _activeIndex = 0;
    Storage.saveActiveIndex(_activeIndex);
    return save();
}

bool QueueManager::isSDCard() const {
    return Storage.isSDCard();
}
