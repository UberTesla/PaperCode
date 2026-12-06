#pragma once

#include <Arduino.h>

struct CaptivePortalStatus {
    bool checked = false;
    bool detected = false;
    int httpCode = 0;
    String portalUrl;
    String formAction;
    String formMethod;
    String formFields;
    String summary;
};

class WifiPortalProbe {
public:
    void reset();
    CaptivePortalStatus probe();
    bool tryAutoAccept(String &outResult);
    bool submitCustom(const String &url, const String &method, const String &body, String &outResult);
    const CaptivePortalStatus &getStatus() const { return _status; }

private:
    CaptivePortalStatus _status;
    bool httpRequest(const String &url, const String &method, const String &body,
                     int &outCode, String &outLocation, String &outBody);
    void parseFormFromHtml(const String &baseUrl, const String &html);
};

extern WifiPortalProbe PortalProbe;
