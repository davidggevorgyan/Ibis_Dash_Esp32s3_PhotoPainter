#pragma once
#include <algorithm>
#include <cctype>
#include <string>

inline std::string keepOrReplace(const std::string &saved, const std::string &incoming) {
  return incoming.empty() ? saved : incoming;
}

inline bool passwordOk(const std::string &p) { return p.size() >= 8 && p.size() <= 64; }

// Seconds to refuse further tries after this many consecutive failures.
inline int lockoutSeconds(int failures) {
  if (failures < 3) return 0;
  if (failures > 9) return 300;
  int s = 5 << (failures - 3);
  return s > 300 ? 300 : s;
}

// Accepts the pasted redirect address or the bare code. Returns "" if unusable.
inline std::string extractStravaCode(const std::string &pasted) {
  size_t first = pasted.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return "";
  std::string s = pasted.substr(first, pasted.find_last_not_of(" \t\r\n") - first + 1);
  size_t at = s.find("code=");
  if (at != std::string::npos) {
    s = s.substr(at + 5);
    s = s.substr(0, s.find('&'));
  }
  for (char c : s) {
    if (!std::isalnum((unsigned char)c)) return "";
  }
  return s;
}

inline std::string trimmed(const std::string &s) {
  size_t first = s.find_first_not_of(" \t\r\n");
  if (first == std::string::npos) return "";
  return s.substr(first, s.find_last_not_of(" \t\r\n") - first + 1);
}

inline bool isNumber(const std::string &s) {
  for (char c : s) {
    if (!std::isdigit((unsigned char)c)) return false;
  }
  return !s.empty();
}

inline bool isAlphanumeric(const std::string &s) {
  for (char c : s) {
    if (!std::isalnum((unsigned char)c)) return false;
  }
  return !s.empty();
}

// Trimmed Strava fields. Blank is allowed: not set yet, or keep the saved secret.
inline bool validCredentials(const std::string &id, const std::string &secret, const std::string &token) {
  return (id.empty() || isNumber(id)) && (secret.empty() || isAlphanumeric(secret)) &&
         (token.empty() || isAlphanumeric(token));
}

// An empty password means an open network; 64 characters are a raw WPA key.
inline bool validWifi(const std::string &ssid, const std::string &password) {
  if (ssid.empty() || ssid.size() > 32) return false;
  if (password.size() == 64) {
    for (char c : password) {
      if (!std::isxdigit((unsigned char)c)) return false;
    }
    return true;
  }
  return password.empty() || (password.size() >= 8 && password.size() <= 63);
}

// A blank password keeps the saved one for the same network only.
inline std::string wifiPasswordToUse(const std::string &savedSsid, const std::string &savedPassword,
                                     const std::string &ssid, const std::string &password) {
  return password.empty() && ssid == savedSsid ? savedPassword : password;
}

inline bool validSport(const std::string &s) {
  return s == "Run" || s == "Ride" || s == "Swim" || s == "Hike" || s == "Walk";
}

inline bool validUnits(const std::string &units) { return units == "km" || units == "mi"; }

// In kilometres, hours, activities or metres climbed, whatever the units on the screen.
inline bool validGoal(const std::string &type, float goal) {
  const float most = type == "time" ? 8784 : type == "count" ? 10000 : type == "elevation" ? 300000 : 100000;
  return goal >= 1 && goal <= most && (type != "count" || goal == (int)goal);
}

inline bool validNumbers(int refreshHours, int trackPeriod) {
  return refreshHours >= 1 && refreshHours <= 168 && trackPeriod >= 0 && trackPeriod <= 2;
}

// When to replace each pair of shoes, in kilometres by Strava's id: "g123=800,g456=600".
// Pairs without a limit use the settings page's default.
inline bool validShoeLimits(const std::string &text) {
  std::string seen = ",";
  for (size_t at = 0; !text.empty() && at <= text.size();) {
    const size_t end = std::min(text.find(',', at), text.size());
    const size_t equals = text.find('=', at);
    if (equals == std::string::npos || equals >= end) return false;
    const std::string id = text.substr(at, equals - at), limit = text.substr(equals + 1, end - equals - 1);
    if (!isAlphanumeric(id) || !isNumber(limit) || limit.size() > 4) return false;
    if (std::stoi(limit) < 50 || std::stoi(limit) > 5000 || seen.find("," + id + ",") != std::string::npos) return false;
    seen += id + ",";
    at = end + 1;
  }
  return true;
}

static const int DEFAULT_SHOE_KM = 800;

// The limit chosen for one pair in a valid list of limits.
inline int shoeLimit(const std::string &limits, const std::string &id) {
  const std::string wanted = "," + id + "=";
  const std::string all = "," + limits;
  const size_t at = all.find(wanted);
  return at == std::string::npos ? DEFAULT_SHOE_KM : std::stoi(all.substr(at + wanted.size()));
}

static const size_t MAX_REQUEST_HEAD = 4096;
static const size_t MAX_REQUEST_BODY = 2048;

static const size_t MAX_UPLOAD_BODY = 0x300000;  // one app slot

enum RequestState { REQUEST_INCOMPLETE, REQUEST_READY, REQUEST_UPLOAD, REQUEST_TOO_LARGE, REQUEST_BAD };

struct RequestSize {
  size_t head, body;
};

inline std::string lowercase(std::string s) {
  for (char &c : s) c = std::tolower((unsigned char)c);
  return s;
}

// Judges the buffered start of an HTTP request before the web server library parses it:
// the library itself reads any amount of data and blocks until it arrives.
// REQUEST_UPLOAD: the head of a firmware upload is complete; its body may be large and
// must not be read before the sender has been checked.
inline RequestState requestState(const char *data, size_t length, RequestSize *size = nullptr) {
  const std::string s(data, length);
  const size_t end = s.find("\r\n\r\n");
  if (end == std::string::npos) return length >= MAX_REQUEST_HEAD ? REQUEST_TOO_LARGE : REQUEST_INCOMPLETE;
  if (end + 4 > MAX_REQUEST_HEAD) return REQUEST_TOO_LARGE;

  const bool upload = s.compare(0, 33, "POST /api/update/upload HTTP/1.1\r") == 0;
  const size_t limit = upload ? MAX_UPLOAD_BODY : MAX_REQUEST_BODY;
  size_t body = 0;
  bool hasLength = false;
  for (size_t at = 0; at <= end;) {
    const size_t next = s.find("\r\n", at);
    const std::string line = s.substr(at, next - at);
    for (char c : line) {
      if (c == '\r' || c == '\n' || c == '\0') return REQUEST_BAD;
    }
    if (at > 0) {
      const size_t colon = line.find(':');
      if (colon == std::string::npos) return REQUEST_BAD;
      const std::string name = lowercase(line.substr(0, colon));
      std::string value = line.substr(colon + 1);
      value.erase(0, value.find_first_not_of(" \t"));
      value.erase(value.find_last_not_of(" \t") + 1);
      if (name == "transfer-encoding") return REQUEST_BAD;
      if (name == "content-type" && lowercase(value).compare(0, 10, "multipart/") == 0) return REQUEST_BAD;
      if (name == "content-length") {
        if (hasLength || value.empty() || value.find_first_not_of("0123456789") != std::string::npos) {
          return REQUEST_BAD;
        }
        hasLength = true;
        for (char c : value) {
          body = body * 10 + (c - '0');
          if (body > limit) return REQUEST_TOO_LARGE;
        }
      }
    }
    at = next + 2;
  }
  if (size) *size = {end + 4, body};
  if (upload) return body > 0 ? REQUEST_UPLOAD : REQUEST_BAD;
  return length >= end + 4 + body ? REQUEST_READY : REQUEST_INCOMPLETE;
}

// The first header of that name (given in lower case) in a request head, or "".
inline std::string headerValue(const std::string &head, const std::string &name) {
  for (size_t at = head.find("\r\n"); at != std::string::npos; at = head.find("\r\n", at + 2)) {
    const size_t start = at + 2;
    const size_t colon = start + name.size();
    if (colon < head.size() && head[colon] == ':' && lowercase(head.substr(start, name.size())) == name) {
      return trimmed(head.substr(colon + 1, head.find("\r\n", colon) - colon - 1));
    }
  }
  return "";
}

// The frame's own names only, so another website cannot reach it under a name of its own.
inline bool hostAllowed(const std::string &host, const std::string &ip) {
  std::string h = lowercase(host);
  if (h.size() > 3 && h.compare(h.size() - 3, 3, ":80") == 0) h.erase(h.size() - 3);
  return !h.empty() && (h == "stravaframe.local" || h == ip || h == "192.168.4.1");
}

inline bool originAllowed(const std::string &origin, const std::string &host) {
  return origin.empty() || lowercase(origin) == "http://" + lowercase(host);
}

inline std::string cookieValue(const std::string &header, const std::string &name) {
  for (size_t at = 0; at < header.size();) {
    size_t end = header.find(';', at);
    if (end == std::string::npos) end = header.size();
    while (at < end && header[at] == ' ') at++;
    if (header.compare(at, name.size() + 1, name + "=") == 0) {
      return header.substr(at + name.size() + 1, end - at - name.size() - 1);
    }
    at = end + 1;
  }
  return "";
}

inline bool constantTimeEquals(const void *a, const void *b, size_t length) {
  const unsigned char *x = (const unsigned char *)a, *y = (const unsigned char *)b;
  unsigned char difference = 0;
  for (size_t i = 0; i < length; i++) difference |= x[i] ^ y[i];
  return difference == 0;
}

inline std::string urlEncode(const std::string &s) {
  static const char hex[] = "0123456789ABCDEF";
  std::string out;
  for (unsigned char c : s) {
    if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') {
      out += c;
    } else {
      out += '%';
      out += hex[c >> 4];
      out += hex[c & 15];
    }
  }
  return out;
}
