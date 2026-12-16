#pragma once

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

using std::min;
using std::max;

template <typename T>
inline T constrain(T x, T a, T b) {
    return (x < a) ? a : ((x > b) ? b : x);
}

class String {
public:
    String() = default;
    String(const char *s) : _s(s ? s : "") {}
    String(const std::string &s) : _s(s) {}

    size_t length() const { return _s.size(); }
    const char *c_str() const { return _s.c_str(); }
    char charAt(size_t i) const { return (i < _s.size()) ? _s[i] : '\0'; }

    bool startsWith(const char *prefix) const {
        if (!prefix) return false;
        const size_t n = std::strlen(prefix);
        return _s.size() >= n && _s.compare(0, n, prefix) == 0;
    }

    int indexOf(char c, size_t from = 0) const {
        const size_t pos = _s.find(c, from);
        return (pos == std::string::npos) ? -1 : static_cast<int>(pos);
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
        for (char &c : _s) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
    }

    bool operator==(const char *rhs) const { return _s == (rhs ? rhs : ""); }
    bool operator==(const String &rhs) const { return _s == rhs._s; }
    bool operator!=(const String &rhs) const { return _s != rhs._s; }
    String &operator+=(char c) { _s += c; return *this; }
    String &operator+=(const char *s) { if (s) _s += s; return *this; }
    String &operator+=(const String &rhs) { _s += rhs._s; return *this; }
    String operator+(const String &rhs) const { return String(_s + rhs._s); }

private:
    std::string _s;
};
