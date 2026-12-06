#include "queue_manager.h"
#include "../config/app_config.h"
#include <ArduinoJson.h>

namespace {

BarcodeItem readBarcodeObject(JsonObject obj, const String &fallbackId) {
    BarcodeItem item;
    item.id = obj["id"] | fallbackId;
    if (item.id.length() == 0) item.id = fallbackId;
    item.title = obj["title"] | "Barcode";
    item.code = obj["code"] | "";
    item.type = obj["type"] | "auto";
    item.notes = obj["notes"] | "";
    item.count = max<int32_t>(0, obj["count"] | 0);
    item.inLibrary = obj["inLibrary"].is<bool>() ? obj["inLibrary"].as<bool>() : true;
    return item;
}

void writeBarcodeObject(JsonObject obj, const BarcodeItem &item) {
    obj["id"] = item.id;
    obj["title"] = item.title;
    obj["code"] = item.code;
    obj["type"] = item.type;
    obj["notes"] = item.notes;
    if (item.count > 0) obj["count"] = item.count;
    if (!item.inLibrary) obj["inLibrary"] = false;
}

}  // namespace

String QueueManager::exportJson() const {
    JsonDocument doc;
    doc["version"] = QUEUE_SCHEMA_VERSION;

    JsonArray libArr = doc["library"].to<JsonArray>();
    for (const auto &item : _library) {
        writeBarcodeObject(libArr.add<JsonObject>(), item);
    }

    JsonArray plArr = doc["playlists"].to<JsonArray>();
    for (const auto &pl : _playlists) {
        JsonObject obj = plArr.add<JsonObject>();
        obj["id"] = pl.id;
        obj["name"] = pl.name;
        JsonArray ids = obj["itemIds"].to<JsonArray>();
        for (const auto &id : pl.itemIds) {
            ids.add(id);
        }
    }

    JsonArray qArr = doc["queue"].to<JsonArray>();
    for (const auto &id : _queueIds) {
        qArr.add(id);
    }

    doc["activePlaylistId"] = _activePlaylistId;

    String output;
    serializeJson(doc, output);
    return output;
}

bool QueueManager::parseJson(const String &jsonStr) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonStr);
    if (err) {
        Serial.printf("[QUEUE] deserializeJson failed: %s\n", err.f_str());
        return false;
    }

    // Legacy v1 flat array: [ {id, title, code, type, notes}, ... ]
    if (doc.is<JsonArray>()) {
        JsonArray array = doc.as<JsonArray>();
        if (array.isNull() || array.size() == 0) {
            return false;
        }
        _library.clear();
        _playlists.clear();
        _queueIds.clear();
        _activePlaylistId = "";

        for (JsonObject obj : array) {
            BarcodeItem item = readBarcodeObject(obj, generateId("b"));
            if (item.code.length() == 0) continue;
            if (findLibraryIndex(item.id) >= 0) {
                item.id = generateId("b");
            }
            _library.push_back(item);
            _queueIds.push_back(item.id);
        }
        return !_library.empty();
    }

    // v2 schema object: { version, library, playlists, queue, activePlaylistId }
    if (!doc.is<JsonObject>() || !doc["library"].is<JsonArray>()) {
        return false;
    }

    _library.clear();
    _playlists.clear();
    _queueIds.clear();
    _activePlaylistId = doc["activePlaylistId"] | "";

    for (JsonObject obj : doc["library"].as<JsonArray>()) {
        BarcodeItem item = readBarcodeObject(obj, generateId("b"));
        if (item.code.length() == 0) continue;
        if (findLibraryIndex(item.id) >= 0) {
            item.id = generateId("b");
        }
        _library.push_back(item);
    }

    if (doc["playlists"].is<JsonArray>()) {
        for (JsonObject obj : doc["playlists"].as<JsonArray>()) {
            BarcodePlaylist pl;
            pl.id = obj["id"] | generateId("p");
            if (pl.id.length() == 0) pl.id = generateId("p");
            pl.name = obj["name"] | "Playlist";
            if (obj["itemIds"].is<JsonArray>()) {
                for (JsonVariant v : obj["itemIds"].as<JsonArray>()) {
                    String id = v.as<String>();
                    if (id.length() > 0) pl.itemIds.push_back(id);
                }
            }
            if (pl.name.length() > 0) {
                _playlists.push_back(pl);
            }
        }
    }

    if (doc["queue"].is<JsonArray>()) {
        for (JsonVariant v : doc["queue"].as<JsonArray>()) {
            String id = v.as<String>();
            if (id.length() > 0) _queueIds.push_back(id);
        }
    }

    pruneDanglingIds();
    return !_library.empty() || !_playlists.empty();
}
