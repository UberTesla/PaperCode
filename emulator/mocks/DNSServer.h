#pragma once

#include <stdint.h>

class DNSServer {
public:
    DNSServer() {}
    void start(uint16_t, const char *, ...) {}
    void stop() {}
    void processNextRequest() {}
};
