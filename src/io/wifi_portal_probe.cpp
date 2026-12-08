#include "wifi_portal_probe.h"
#include "../config/app_config.h"
#include <WiFiClient.h>
#include <WiFiClientSecure.h>

WifiPortalProbe PortalProbe;

namespace {

bool parseHttpUrl(const String &url, String &host, uint16_t &port, String &path, bool &isHttps) {
    isHttps = url.startsWith("https://");
    int start = url.indexOf("://");
    if (start < 0) return false;
    start += 3;
    const int slash = url.indexOf('/', start);
    const String hostPort = (slash >= 0) ? url.substring(start, slash) : url.substring(start);
    path = (slash >= 0) ? url.substring(slash) : "/";
    const int colon = hostPort.indexOf(':');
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
    const char q = tag.charAt(idx);
    if (q == '"' || q == '\'') {
        const int end = tag.indexOf(q, idx + 1);
        return (end > idx) ? tag.substring(idx + 1, end) : "";
    }
    int end = idx;
    while (end < static_cast<int>(tag.length()) && tag.charAt(end) != ' ' && tag.charAt(end) != '>') end++;
    return tag.substring(idx, end);
}

String urlEncodeSimple(const String &s) {
    String out;
    for (size_t i = 0; i < s.length(); i++) {
        const char c = s.charAt(i);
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
    const String origin = String(isHttps ? "https://" : "http://") + host + ((port != 80 && port != 443) ? (":" + String(port)) : "");
    if (rel.startsWith("/")) return origin + rel;
    const int lastSlash = path.lastIndexOf('/');
    return origin + ((lastSlash >= 0) ? path.substring(0, lastSlash + 1) : "/") + rel;
}

bool sendHttpOverClient(Client &client, const String &host, uint16_t port, bool isHttps,
                        const String &path, const String &method, const String &body,
                        int &outCode, String &outLocation, String &outBody) {
    const String hostHdr = ((isHttps && port != 443) || (!isHttps && port != 80)) ? (host + ":" + String(port)) : host;
    client.print(method + " " + path + " HTTP/1.1\r\nHost: " + hostHdr + "\r\nUser-Agent: PaperCode/1.0\r\nConnection: close\r\n");
    if (method == "POST") {
        client.print("Content-Type: application/x-www-form-urlencoded\r\nContent-Length: " + String(body.length()) + "\r\n\r\n");
        client.print(body);
    } else {
        client.print("\r\n");
    }

    const uint32_t startMs = millis();
    while (!client.available() && client.connected() && (millis() - startMs) < PORTAL_PROBE_TIMEOUT_MS) delay(10);
    if (!client.available()) { client.stop(); return false; }

    String statusLine = client.readStringUntil('\n');
    statusLine.trim();
    const int sp1 = statusLine.indexOf(' ');
    if (sp1 > 0) outCode = statusLine.substring(sp1 + 1).toInt();

    while (client.connected() || client.available()) {
        String line = client.readStringUntil('\n');
        line.trim();
        if (line.length() == 0) break;
        String lower = line;
        lower.toLowerCase();
        if (lower.startsWith("location:")) { outLocation = line.substring(9); outLocation.trim(); }
    }
    while ((client.connected() || client.available()) && outBody.length() < PORTAL_MAX_BODY_BYTES) {
        const int c = client.read();
        if (c < 0) { delay(5); continue; }
        outBody += static_cast<char>(c);
    }
    client.stop();
    return outCode > 0;
}

String extractMetaRefreshUrl(const String &baseUrl, const String &html) {
    String lower = html;
    lower.toLowerCase();
    for (int pos = 0; pos < static_cast<int>(lower.length());) {
        const int mStart = lower.indexOf("<meta", pos);
        if (mStart < 0) break;
        const int mEnd = lower.indexOf('>', mStart);
        if (mEnd < 0) break;
        const String tag = html.substring(mStart, mEnd + 1);
        String equiv = extractAttr(tag, "http-equiv");
        equiv.toLowerCase();
        if (equiv == "refresh") {
            const String content = extractAttr(tag, "content");
            String cLow = content;
            cLow.toLowerCase();
            const int uIdx = cLow.indexOf("url=");
            if (uIdx >= 0) {
                String rel = content.substring(uIdx + 4);
                rel.trim(); rel.replace("'", ""); rel.replace("\"", "");
                if (rel.length() > 0) return resolveUrl(baseUrl, rel);
            }
        }
        pos = mEnd + 1;
    }
    return "";
}

String extractPortalClickUrl(const String &baseUrl, const String &html) {
    static const char *const kKw[] = {"accept", "agree", "continue", "connect", "login", "allow", "proceed", "submit"};
    String lower = html;
    lower.toLowerCase();
    for (int pos = 0; pos < static_cast<int>(lower.length());) {
        const int aStart = lower.indexOf("<a", pos);
        if (aStart < 0) break;
        const int aTagEnd = lower.indexOf('>', aStart);
        if (aTagEnd < 0) break;
        const int aClose = lower.indexOf("</a>", aTagEnd);
        const String snippet = (aClose > aTagEnd) ? lower.substring(aStart, aClose) : lower.substring(aStart, aTagEnd + 1);
        const String href = extractAttr(html.substring(aStart, aTagEnd + 1), "href");
        if (href.length() > 0 && !href.startsWith("#") && !href.startsWith("javascript:")) {
            for (const char *kw : kKw) { if (snippet.indexOf(kw) >= 0) return resolveUrl(baseUrl, href); }
        }
        pos = aTagEnd + 1;
    }
    return "";
}

bool isRedirectCode(int c) { return c == 301 || c == 302 || c == 303 || c == 307 || c == 308; }

}  // namespace

void WifiPortalProbe::reset() { _status = CaptivePortalStatus{}; }

bool WifiPortalProbe::httpRequest(const String &url, const String &method, const String &body,
                                  int &outCode, String &outLocation, String &outBody) {
    outCode = 0; outLocation = ""; outBody = "";
    String host, path;
    uint16_t port = 80;
    bool isHttps = false;
    if (!parseHttpUrl(url, host, port, path, isHttps)) return false;

    if (isHttps) {
        WiFiClientSecure client;
        client.setInsecure();
        client.setTimeout(PORTAL_PROBE_TIMEOUT_MS / 1000);
        if (!client.connect(host.c_str(), port, PORTAL_PROBE_TIMEOUT_MS)) return false;
        return sendHttpOverClient(client, host, port, true, path, method, body, outCode, outLocation, outBody);
    }
    WiFiClient client;
    client.setTimeout(PORTAL_PROBE_TIMEOUT_MS / 1000);
    if (!client.connect(host.c_str(), port, PORTAL_PROBE_TIMEOUT_MS)) return false;
    return sendHttpOverClient(client, host, port, false, path, method, body, outCode, outLocation, outBody);
}

void WifiPortalProbe::parseFormFromHtml(const String &baseUrl, const String &html) {
    String lower = html;
    lower.toLowerCase();
    const int fStart = lower.indexOf("<form");
    if (fStart < 0) return;
    const int fTagEnd = lower.indexOf('>', fStart);
    if (fTagEnd < 0) return;
    int fEnd = lower.indexOf("</form>", fTagEnd);
    if (fEnd < 0) fEnd = html.length();

    const String formTag = html.substring(fStart, fTagEnd + 1);
    String method = extractAttr(formTag, "method");
    method.toUpperCase();
    _status.formAction = resolveUrl(baseUrl, extractAttr(formTag, "action"));
    _status.formMethod = (method == "POST") ? "POST" : "GET";

    String fields;
    for (int pos = fTagEnd + 1; pos < fEnd;) {
        const int iStart = lower.indexOf("<input", pos);
        if (iStart < 0 || iStart >= fEnd) break;
        const int iEnd = lower.indexOf('>', iStart);
        if (iEnd < 0 || iEnd >= fEnd) break;
        const String tag = html.substring(iStart, iEnd + 1);
        const String name = extractAttr(tag, "name");
        if (name.length() > 0) {
            if (fields.length() > 0) fields += "&";
            fields += urlEncodeSimple(name) + "=" + urlEncodeSimple(extractAttr(tag, "value"));
        }
        pos = iEnd + 1;
    }
    _status.formFields = fields;
}

CaptivePortalStatus WifiPortalProbe::probe() {
    reset();
    _status.checked = true;
    String curUrl = String("http://") + PORTAL_PROBE_HOST + PORTAL_PROBE_PATH;
    int code = 0;
    String loc, body;
    if (!httpRequest(curUrl, "GET", "", code, loc, body)) {
        _status.summary = "Offline / probe unreachable";
        return _status;
    }
    _status.httpCode = code;
    if (code == 204) { _status.summary = "Open internet (no portal)"; return _status; }

    _status.detected = true;
    for (int hop = 0; hop < PORTAL_MAX_REDIRECTS && isRedirectCode(code) && loc.length() > 0; hop++) {
        curUrl = resolveUrl(curUrl, loc);
        int rCode = 0;
        String rLoc, rBody;
        if (!httpRequest(curUrl, "GET", "", rCode, rLoc, rBody)) break;
        code = rCode; loc = rLoc; body = rBody;
    }
    _status.portalUrl = curUrl;

    parseFormFromHtml(_status.portalUrl, body);
    if (_status.formAction.length() == 0) {
        const String metaUrl = extractMetaRefreshUrl(_status.portalUrl, body);
        int mCode = 0;
        String mLoc, mBody;
        if (metaUrl.length() > 0 && httpRequest(metaUrl, "GET", "", mCode, mLoc, mBody)) {
            _status.portalUrl = metaUrl;
            parseFormFromHtml(_status.portalUrl, mBody);
            body = mBody;
        }
    }
    if (_status.formAction.length() == 0) {
        const String clickUrl = extractPortalClickUrl(_status.portalUrl, body);
        if (clickUrl.length() > 0) { _status.formAction = clickUrl; _status.formMethod = "GET"; }
    }

    _status.summary = _status.formAction.length() > 0
                          ? ("Portal action ready (" + _status.formMethod + ")")
                          : ("Captive portal HTTP " + String(code));
    Serial.printf("[PORTAL] Detected: %s -> %s\n", _status.summary.c_str(), _status.portalUrl.c_str());
    return _status;
}

bool WifiPortalProbe::tryAutoAccept(String &outResult) {
    if (!_status.checked) probe();
    if (!_status.detected) { outResult = "No captive portal active"; return true; }
    const String target = _status.formAction.length() > 0 ? _status.formAction : _status.portalUrl;
    const String method = _status.formMethod.length() > 0 ? _status.formMethod : "GET";
    return submitCustom(target, method, _status.formFields, outResult);
}

bool WifiPortalProbe::submitCustom(const String &url, const String &method, const String &body, String &outResult) {
    String target = url.length() > 0 ? url : _status.portalUrl;
    String m = method;
    m.toUpperCase();
    if (m != "POST") m = "GET";
    if (m == "GET" && body.length() > 0 && target.indexOf('?') < 0) target += "?" + body;
    int code = 0;
    String loc, respBody;
    if (!httpRequest(target, m, m == "POST" ? body : "", code, loc, respBody)) {
        outResult = "Portal request failed (unreachable)";
        return false;
    }
    probe();
    outResult = _status.detected ? ("Submitted (HTTP " + String(code) + "), portal still active")
                                 : "Portal accepted — online!";
    return !_status.detected;
}
