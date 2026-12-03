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

    BarcodeFormat getFormat() const {
        return BarcodeEngine::parseFormat(type);
    }
};

class QueueManager {
public:
    QueueManager();
    bool begin();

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

    bool save();
    bool load();

    String exportJson() const;
    bool importJson(const String &jsonStr);

    bool isSDCard() const;

private:
    std::vector<BarcodeItem> _items;
    int _activeIndex;

    void createDefaultQueue();
    bool parseJsonArray(const String &jsonStr);
};

extern QueueManager Queue;
