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

bool QueueManager::parseJson(const String &jsonStr, bool merge) {
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, jsonStr);
    if (err) {
        Serial.printf("[QUEUE] deserializeJson failed: %s\n", err.f_str());
        return false;
    }

    const bool isV1Array = doc.is<JsonArray>();
    const bool isV2Object = doc.is<JsonObject>() && doc["library"].is<JsonArray>();
    if (!isV1Array && !isV2Object) return false;
    if (isV1Array && doc.as<JsonArray>().size() == 0) return false;

    if (!merge) {
        _library.clear();
        _playlists.clear();
        _queueIds.clear();
        _activePlaylistId = isV2Object ? String(doc["activePlaylistId"] | "") : "";
    }

    struct IdAlias { String orig; String mapped; };
    std::vector<IdAlias> idMap;
    auto resolveId = [&idMap](const String &orig) -> String {
        for (const auto &entry : idMap) {
            if (entry.orig == orig) return entry.mapped;
        }
        return orig;
    };
    auto containsId = [](const std::vector<String> &vec, const String &val) -> bool {
        for (const auto &s : vec) { if (s == val) return true; }
        return false;
    };

    JsonArray libSource = isV1Array ? doc.as<JsonArray>() : doc["library"].as<JsonArray>();
    bool importedAny = false;
    for (JsonObject obj : libSource) {
        BarcodeItem item = readBarcodeObject(obj, "");
        if (item.code.length() == 0) continue;
        importedAny = true;
        const String origId = item.id;

        int matchIdx = -1;
        if (merge) {
            if (origId.length() > 0) {
                const int byId = findLibraryIndex(origId);
                if (byId >= 0 && _library[static_cast<size_t>(byId)].code == item.code) matchIdx = byId;
            }
            if (matchIdx < 0) {
                for (size_t i = 0; i < _library.size(); i++) {
                    if (_library[i].code == item.code && _library[i].type == item.type) {
                        matchIdx = static_cast<int>(i);
                        break;
                    }
                }
            }
        }

        String mappedId;
        if (matchIdx >= 0) {
            BarcodeItem &existing = _library[static_cast<size_t>(matchIdx)];
            existing.count = max(existing.count, item.count);
            existing.inLibrary = (existing.inLibrary || item.inLibrary);
            if (existing.title.length() == 0 && item.title.length() > 0) existing.title = item.title;
            if (existing.notes.length() == 0 && item.notes.length() > 0) existing.notes = item.notes;
            mappedId = existing.id;
        } else {
            if (item.id.length() == 0 || findLibraryIndex(item.id) >= 0) {
                item.id = generateId("b");
            }
            _library.push_back(item);
            mappedId = item.id;
        }

        if (origId.length() > 0) idMap.push_back({origId, mappedId});
        if (isV1Array && !containsId(_queueIds, mappedId)) {
            _queueIds.push_back(mappedId);
        }
    }

    if (isV2Object && doc["playlists"].is<JsonArray>()) {
        for (JsonObject obj : doc["playlists"].as<JsonArray>()) {
            BarcodePlaylist pl;
            pl.id = obj["id"] | "";
            pl.name = obj["name"] | "Playlist";
            if (pl.name.length() == 0) continue;
            importedAny = true;
            if (obj["itemIds"].is<JsonArray>()) {
                for (JsonVariant v : obj["itemIds"].as<JsonArray>()) {
                    const String id = resolveId(v.as<String>());
                    if (id.length() > 0) pl.itemIds.push_back(id);
                }
            }

            int matchPl = (merge && pl.id.length() > 0) ? findPlaylistIndex(pl.id) : -1;
            if (merge && matchPl < 0) {
                for (size_t i = 0; i < _playlists.size(); i++) {
                    if (_playlists[i].name == pl.name) { matchPl = static_cast<int>(i); break; }
                }
            }
            if (matchPl >= 0) {
                BarcodePlaylist &existingPl = _playlists[static_cast<size_t>(matchPl)];
                for (const auto &id : pl.itemIds) {
                    if (!containsId(existingPl.itemIds, id)) existingPl.itemIds.push_back(id);
                }
            } else {
                if (pl.id.length() == 0 || findPlaylistIndex(pl.id) >= 0) pl.id = generateId("p");
                _playlists.push_back(pl);
            }
        }
    }

    if (isV2Object && doc["queue"].is<JsonArray>()) {
        for (JsonVariant v : doc["queue"].as<JsonArray>()) {
            const String id = resolveId(v.as<String>());
            if (id.length() > 0 && (!merge || !containsId(_queueIds, id))) {
                _queueIds.push_back(id);
            }
        }
    }

    pruneDanglingIds();
    return importedAny && (!_library.empty() || !_playlists.empty());
}
