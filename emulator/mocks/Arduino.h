#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>

#ifndef ARDUINO
#define ARDUINO 100
#endif

#ifndef ARDUINOJSON_ENABLE_ARDUINO_STRING
#define ARDUINOJSON_ENABLE_ARDUINO_STRING 1
#endif
#ifndef ARDUINOJSON_ENABLE_ARDUINO_STREAM
#define ARDUINOJSON_ENABLE_ARDUINO_STREAM 0
#endif
#ifndef ARDUINOJSON_ENABLE_ARDUINO_PRINT
#define ARDUINOJSON_ENABLE_ARDUINO_PRINT 0
#endif
#ifndef ARDUINOJSON_ENABLE_PROGMEM
#define ARDUINOJSON_ENABLE_PROGMEM 1
#endif

#ifndef PROGMEM
#define PROGMEM
#endif

class __FlashStringHelper;
#define F(string_literal) (reinterpret_cast<const __FlashStringHelper *>(string_literal))
#define pgm_read_byte(addr)   (*reinterpret_cast<const uint8_t *>(addr))
#define pgm_read_word(addr)   (*reinterpret_cast<const uint16_t *>(addr))
#define pgm_read_dword(addr)  (*reinterpret_cast<const uint32_t *>(addr))
#define pgm_read_float(addr)  (*reinterpret_cast<const float *>(addr))
#define pgm_read_double(addr) (*reinterpret_cast<const double *>(addr))
#define pgm_read_ptr(addr)    (*reinterpret_cast<const void *const *>(addr))
#define memcpy_P(dst, src, n) std::memcpy((dst), (src), (n))

#ifndef DEC
#define DEC 10
#define HEX 16
#define OCT 8
#define BIN 2
#endif

enum {
    INPUT = 0,
    OUTPUT = 1,
    INPUT_PULLUP = 2
};

enum {
    LOW = 0,
    HIGH = 1
};

using std::abs;
using std::max;
using std::min;

template <typename T>
inline T constrain(T x, T a, T b) {
    return (x < a) ? a : ((x > b) ? b : x);
}

inline long map(long x, long inMin, long inMax, long outMin, long outMax) {
    if (inMax == inMin) return outMin;
    return (x - inMin) * (outMax - outMin) / (inMax - inMin) + outMin;
}

class String {
public:
    String() = default;
    String(const String &) = default;
    String(String &&) = default;
    String &operator=(const String &) = default;
    String &operator=(String &&) = default;
    String(const char *s) : _s(s ? s : "") {}
    String(const std::string &s) : _s(s) {}
    String(char c) : _s(1, c) {}

    template <typename T,
              typename std::enable_if<
                  std::is_integral<T>::value &&
                  !std::is_same<T, char>::value &&
                  !std::is_same<T, bool>::value, int>::type = 0>
    String(T val) : _s(std::to_string(val)) {}

    String &operator=(const char *s) {
        if (s) _s = s;
        else _s.clear();
        return *this;
    }

    size_t length() const { return _s.size(); }
    bool isEmpty() const { return _s.empty(); }
    const char *c_str() const { return _s.c_str(); }
    char charAt(size_t i) const { return (i < _s.size()) ? _s[i] : '\0'; }
    void reserve(size_t n) { _s.reserve(n); }

    bool concat(const char *s, size_t len) {
        if (!s || len == 0) return true;
        _s.append(s, len);
        return true;
    }

    bool concat(const char *s) {
        if (!s) return true;
        _s.append(s);
        return true;
    }

    bool concat(char c) {
        _s.push_back(c);
        return true;
    }

    bool startsWith(const char *prefix) const {
        if (!prefix) return false;
        const size_t n = std::strlen(prefix);
        return _s.size() >= n && _s.compare(0, n, prefix) == 0;
    }

    bool startsWith(const String &prefix) const {
        return startsWith(prefix.c_str());
    }

    int indexOf(char c, size_t from = 0) const {
        const size_t pos = _s.find(c, from);
        return (pos == std::string::npos) ? -1 : static_cast<int>(pos);
    }

    int indexOf(const char *s, size_t from = 0) const {
        if (!s) return -1;
        const size_t pos = _s.find(s, from);
        return (pos == std::string::npos) ? -1 : static_cast<int>(pos);
    }

    int indexOf(const String &s, size_t from = 0) const {
        return indexOf(s.c_str(), from);
    }

    String substring(size_t start) const {
        if (start >= _s.size()) return String("");
        return String(_s.substr(start));
    }

    String substring(size_t start, size_t end) const {
        if (start >= _s.size() || end <= start) return String("");
        return String(_s.substr(start, end - start));
    }

    void toLowerCase() {
        for (char &c : _s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }

    void toUpperCase() {
        for (char &c : _s) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }

    void trim() {
        size_t a = 0;
        while (a < _s.size() && std::isspace(static_cast<unsigned char>(_s[a]))) a++;
        size_t b = _s.size();
        while (b > a && std::isspace(static_cast<unsigned char>(_s[b - 1]))) b--;
        if (a > 0 || b < _s.size()) _s = _s.substr(a, b - a);
    }

    void remove(size_t index, size_t count = 1) {
        if (index < _s.size()) _s.erase(index, count);
    }

    bool operator==(const char *rhs) const { return _s == (rhs ? rhs : ""); }
    bool operator==(const String &rhs) const { return _s == rhs._s; }
    bool operator!=(const char *rhs) const { return !(*this == rhs); }
    bool operator!=(const String &rhs) const { return _s != rhs._s; }

    String &operator+=(char c) { _s += c; return *this; }
    String &operator+=(const char *s) { if (s) _s += s; return *this; }
    String &operator+=(const String &rhs) { _s += rhs._s; return *this; }

    String operator+(const char *rhs) const { return String(_s + (rhs ? rhs : "")); }
    String operator+(const String &rhs) const { return String(_s + rhs._s); }
    String operator+(char c) const {
        std::string out = _s;
        out.push_back(c);
        return String(out);
    }

private:
    std::string _s;
};

inline String operator+(const char *lhs, const String &rhs) {
    return String(std::string(lhs ? lhs : "") + rhs.c_str());
}

uint32_t millis();
void delay(uint32_t ms);
void pinMode(uint8_t pin, uint8_t mode);
int digitalRead(uint8_t pin);
void digitalWrite(uint8_t pin, uint8_t val);

inline void ledcSetup(uint8_t, double, uint8_t) {}
inline void ledcAttachPin(uint8_t, uint8_t) {}
inline void ledcWrite(uint8_t, uint32_t) {}
inline void ledcDetachPin(uint8_t) {}

class HardwareSerial {
public:
    void begin(unsigned long) {}
    int available() const;
    int read();
    size_t print(const char *s);
    size_t print(const String &s);
    size_t println(const char *s = "");
    size_t println(const String &s);
    size_t printf(const char *fmt, ...);
    void flush() {}
};

extern HardwareSerial Serial;
