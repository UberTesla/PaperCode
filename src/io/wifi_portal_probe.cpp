#include "wifi_portal_probe.h"
#include "../config/app_config.h"
#include <WiFiClient.h>

WifiPortalProbe PortalProbe;

namespace {

bool parseHttpUrl(const String &url, String &host, uint16_t &port, String &path, bool &isHttps) {
    isHttps = url.startsWith("https://");
    int start = url.indexOf("://");
    if (start < 0) return false;
    start += 3;
    int slash = url.indexOf('/', start);
    String hostPort = (slash >= 0) ? url.substring(start, slash) : url.substring(start);
    path = (slash >= 0) ? url.substring(slash) : "/";
    int colon = hostPort.indexOf(':');
    if (colon >= 0) {
        host = hostPort.substring(0, colon);
        port = static_cast<uint16_t>(hostPort.substring(colon + 1).toInt());
    } else {
        host = hostPort;
        port = isHttps ? 443 : 80;
    }
    return host.length() > 0;
}

String extractAttr(const String &tag, const String &attrName) {
    String lower = tag;
    lower.toLowerCase();
    int idx = lower.indexOf(attrName + "=");
    if (idx < 0) return "";
    idx += attrName.length() + 1;
    if (idx >= static_cast<int>(tag.length())) return "";
    char q = tag.charAt(idx);
    if (q == '"' || q == '\'') {
        int end = tag.indexOf(q, idx + 1);
        return (end > idx) ? tag.substring(idx + 1, end) : "";
    }
    int end = idx;
    while (end < static_cast<int>(tag.length()) && tag.charAt(end) != ' ' && tag.charAt(end) != '>') end++;
    return tag.substring(idx, end);
}

String urlEncodeSimple(const String &s) {
    String out;
    for (size_t i = 0; i < s.length(); i++) {
        char c = s.charAt(i);
        if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') out += c;
        else if (c == ' ') out += '+';
        else { char buf[4]; snprintf(buf, sizeof(buf), "%%%02X", static_cast<unsigned char>(c)); out += buf; }
    }
    return out;
}

String resolveUrl(const String &baseUrl, const String &rel) {
    if (rel.length() == 0) return baseUrl;
    if (rel.startsWith("http://") || rel.startsWith("https://")) return rel;
    String host, path;
    uint16_t port = 80;
    bool isHttps = false;
    if (!parseHttpUrl(baseUrl, host, port, path, isHttps)) return rel;
    String origin = String(isHttps ? "https://" : "http://") + host + ((port != 80 && port != 443) ? (":" + String(port)) : "");
    if (rel.startsWith("/")) return origin + rel;
    int lastSlash = path.lastIndexOf('/');
    String dir = (lastSlash >= 0) ? path.substring(0, lastSlash + 1) : "/";
    return origin + dir + rel;
}

}  // namespace

void WifiPortalProbe::reset() {
    _status = CaptivePortalStatus{};
}

bool WifiPortalProbe::httpRequest(const String &url, const String &method, const String &body,
                                  int &outCode, String &outLocation, String &outBody) {
    outCode = 0;
    outLocation = "";
    outBody = "";
    String host, path;
    uint16_t port = 80;
    bool isHttps = false;
    if (!parseHttpUrl(url, host, port, path, isHttps) || isHttps) {
        return false;
    }

    WiFiClient client;
    client.setTimeout(PORTAL_PROBE_TIMEOUT_MS / 1000);
    if (!client.connect(host.c_str(), port, PORTAL_PROBE_TIMEOUT_MS)) {
        return false;
    }

    client.print(method + " " + path + " HTTP/1.1\r\n");
    client.print("Host: " + host + "\r\n");
    client.print("User-Agent: PaperCode/1.0\r\n");
    client.print("Connection: close\r\n");
    if (method == "POST") {
        client.print("Content-Type: application/x-www-form-urlencoded\r\n");
        client.print("Content-Length: " + String(body.length()) + "\r\n\r\n");
        client.print(body);
    } else {
        client.print("\r\n");
    }

    const uint32_t startMs = millis();
    while (!client.available() && client.connected() && (millis() - startMs) < PORTAL_PROBE_TIMEOUT_MS) {
        delay(10);
    }
    if (!client.available()) { client.stop(); return false; }

    String statusLine = client.readStringUntil('\n');
    statusLine.trim();
    int sp1 = statusLine.indexOf(' ');
    if (sp1 > 0) outCode = statusLine.substring(sp1 + 1).toInt();

    while (client.connected() || client.available()) {
        String line = client.readStringUntil('\n');
        line.trim();
        if (line.length() == 0) break;
        String lower = line;
        lower.toLowerCase();
        if (lower.startsWith("location:")) {
            outLocation = line.substring(9);
            outLocation.trim();
        }
    }

    while ((client.connected() || client.available()) && outBody.length() < PORTAL_MAX_BODY_BYTES) {
        int c = client.read();
        if (c < 0) { delay(5); continue; }
        outBody += static_cast<char>(c);
    }
    client.stop();
    return outCode > 0;
}

void WifiPortalProbe::parseFormFromHtml(const String &baseUrl, const String &html) {
    String lower = html;
    lower.toLowerCase();
    int fStart = lower.indexOf("<form");
    if (fStart < 0) return;
    int fTagEnd = lower.indexOf('>', fStart);
    if (fTagEnd < 0) return;
    int fEnd = lower.indexOf("</form>", fTagEnd);
    if (fEnd < 0) fEnd = html.length();

    String formTag = html.substring(fStart, fTagEnd + 1);
    String action = extractAttr(formTag, "action");
    String method = extractAttr(formTag, "method");
    method.toUpperCase();
    if (method != "POST") method = "GET";
    _status.formAction = resolveUrl(baseUrl, action);
    _status.formMethod = method;

    String fields;
    int pos = fTagEnd + 1;
    while (pos < fEnd) {
        int iStart = lower.indexOf("<input", pos);
        if (iStart < 0 || iStart >= fEnd) break;
        int iEnd = lower.indexOf('>', iStart);
        if (iEnd < 0 || iEnd >= fEnd) break;
        String tag = html.substring(iStart, iEnd + 1);
        String name = extractAttr(tag, "name");
        String val = extractAttr(tag, "value");
        if (name.length() > 0) {
            if (fields.length() > 0) fields += "&";
            fields += urlEncodeSimple(name) + "=" + urlEncodeSimple(val);
        }
        pos = iEnd + 1;
    }
    _status.formFields = fields;
}

CaptivePortalStatus WifiPortalProbe::probe() {
    reset();
    _status.checked = true;
    const String probeUrl = String("http://") + PORTAL_PROBE_HOST + PORTAL_PROBE_PATH;
    int code = 0;
    String loc, body;
    if (!httpRequest(probeUrl, "GET", "", code, loc, body)) {
        _status.summary = "Offline / probe unreachable";
        return _status;
    }

    _status.httpCode = code;
    if (code == 204) {
        _status.detected = false;
        _status.summary = "Open internet (no portal)";
        return _status;
    }

    _status.detected = true;
    _status.portalUrl = loc.length() > 0 ? resolveUrl(probeUrl, loc) : probeUrl;
    if (loc.length() > 0 && _status.portalUrl.startsWith("http://")) {
        int pCode = 0;
        String pLoc, pBody;
        if (httpRequest(_status.portalUrl, "GET", "", pCode, pLoc, pBody)) {
            body = pBody;
        }
    } else if (_status.portalUrl.startsWith("https://")) {
        _status.summary = "HTTPS captive portal (open on phone)";
        return _status;
    }

    parseFormFromHtml(_status.portalUrl, body);
    _status.summary = _status.formAction.length() > 0
                          ? ("Portal form ready (" + _status.formMethod + ")")
                          : ("Captive portal HTTP " + String(code));
    Serial.printf("[PORTAL] Detected: %s -> %s\n", _status.summary.c_str(), _status.portalUrl.c_str());
    return _status;
}

bool WifiPortalProbe::tryAutoAccept(String &outResult) {
    if (!_status.checked) probe();
    if (!_status.detected) { outResult = "No captive portal active"; return true; }
    if (_status.portalUrl.startsWith("https://")) {
        outResult = "HTTPS portal cannot be auto-accepted by ESP32";
        return false;
    }
    String target = _status.formAction.length() > 0 ? _status.formAction : _status.portalUrl;
    String method = _status.formMethod.length() > 0 ? _status.formMethod : "GET";
    return submitCustom(target, method, _status.formFields, outResult);
}

bool WifiPortalProbe::submitCustom(const String &url, const String &method, const String &body, String &outResult) {
    String target = url.length() > 0 ? url : _status.portalUrl;
    String m = method;
    m.toUpperCase();
    if (m != "POST") m = "GET";
    if (m == "GET" && body.length() > 0 && target.indexOf('?') < 0) {
        target += "?" + body;
    }
    int code = 0;
    String loc, respBody;
    if (!httpRequest(target, m, m == "POST" ? body : "", code, loc, respBody)) {
        outResult = "Portal request failed (HTTPS or unreachable)";
        return false;
    }
    probe();
    outResult = _status.detected ? ("Submitted (HTTP " + String(code) + "), portal still active")
                                 : "Portal accepted — online!";
    return !_status.detected;
}
