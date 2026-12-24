#pragma once

#include <Arduino.h>
#include <stdint.h>
#include <stddef.h>
#include <string>

#define FILE_READ  "r"
#define FILE_WRITE "w"

class File {
public:
    File() : _valid(false), _writable(false), _path(nullptr), _data(nullptr) {}
    File(const std::string &path, std::string *store, bool writable)
        : _valid(true), _writable(writable), _path(&path), _data(store) {}

    explicit operator bool() const { return _valid && _data != nullptr; }

    String readString() const {
        return (_data != nullptr) ? String(*_data) : String("");
    }

    size_t print(const String &s) {
        if (!_writable || !_data) return 0;
        *_data = s.c_str();
        return s.length();
    }

    void close() { _valid = false; }

private:
    bool _valid;
    bool _writable;
    const std::string *_path;
    std::string *_data;
};

namespace fs {

class FS {
public:
    virtual ~FS() = default;
    virtual bool exists(const char *path) const = 0;
    virtual File open(const char *path, const char *mode = FILE_READ) = 0;
};

}  // namespace fs
