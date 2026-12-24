#pragma once

#include <stdint.h>
#include "Wire.h"

bool emuTouchReadPoint(int16_t &outX, int16_t &outY);

class TouchDrvGT911 {
public:
    void setPins(int, int) {}
    bool begin(TwoWire &, uint8_t) { return true; }
    void setMaxCoordinates(int16_t maxX, int16_t maxY) {
        _maxX = maxX;
        _maxY = maxY;
    }
    void setSwapXY(bool) {}
    void setMirrorXY(bool, bool) {}

    uint8_t getPoint(int16_t *x, int16_t *y, uint8_t maxPoints) {
        if (!x || !y || maxPoints == 0) return 0;
        int16_t px = 0;
        int16_t py = 0;
        if (!emuTouchReadPoint(px, py)) return 0;
        if (px < 0) px = 0;
        if (py < 0) py = 0;
        if (_maxX > 0 && px > _maxX) px = _maxX;
        if (_maxY > 0 && py > _maxY) py = _maxY;
        x[0] = px;
        y[0] = py;
        return 1;
    }

private:
    int16_t _maxX = 959;
    int16_t _maxY = 539;
};
