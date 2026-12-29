#include <cassert>
#include <cmath>
#include <cstdio>
#include "settings_logic.h"

int main() {
  assert(keepOrReplace("old", "") == "old");
  assert(keepOrReplace("old", "new") == "new");
  assert(keepOrReplace("", "") == "");

  assert(!passwordOk("1234567"));
  assert(passwordOk("12345678"));
  assert(!passwordOk(std::string(65, 'a')));

  assert(lockoutSeconds(0) == 0);
  assert(lockoutSeconds(2) == 0);
  assert(lockoutSeconds(3) == 5);
  assert(lockoutSeconds(4) == 10);
  assert(lockoutSeconds(100) == 300);

  assert(extractStravaCode("http://localhost/?state=&code=abc123&scope=read") == "abc123");
  assert(extractStravaCode("  abc123  ") == "abc123");
  assert(extractStravaCode("http://localhost/?error=access_denied") == "");
  assert(extractStravaCode("http://localhost/?code=ab%26cd") == "");
  assert(extractStravaCode("") == "");

  assert(trimmed(" \tab c\r\n") == "ab c");
  assert(trimmed("  ") == "");
  assert(validCredentials("12345", "abc123", "DEF456"));
  assert(validCredentials("", "", ""));
  assert(!validCredentials("12a45", "", ""));
  assert(!validCredentials("12345", "ab&c", ""));
  assert(!validCredentials("12345", "", "ab c"));

  assert(validWifi("home", "12345678"));
  assert(validWifi("cafe", ""));
  assert(validWifi("home", std::string(64, 'a')));
  assert(!validWifi("home", std::string(64, 'z')));
  assert(!validWifi("home", "1234567"));
  assert(!validWifi("", "12345678"));
  assert(!validWifi(std::string(33, 'a'), ""));

  assert(wifiPasswordToUse("home", "saved123", "home", "") == "saved123");
  assert(wifiPasswordToUse("home", "saved123", "cafe", "") == "");
  assert(wifiPasswordToUse("home", "saved123", "home", "newpass12") == "newpass12");

  assert(validSport("Run") && validSport("Walk") && !validSport("run"));
  assert(validUnits("km") && validUnits("mi") && !validUnits("") && !validUnits("miles"));
  assert(validNumbers(12, 0));
  assert(!validNumbers(0, 0));
  assert(!validNumbers(169, 0));
  assert(!validNumbers(12, 3));
  assert(validGoal("distance", 100000) && !validGoal("distance", 100001));
  assert(validGoal("time", 210.5f) && !validGoal("time", 8785));
  assert(validGoal("count", 225) && !validGoal("count", 225.5f) && !validGoal("count", 10001));
  assert(validGoal("elevation", 984252 * 0.3048f) && !validGoal("elevation", 300100));
  assert(!validGoal("time", 0) && !validGoal("time", NAN));

  auto state = [](const std::string &r) { return requestState(r.data(), r.size()); };
  assert(state("GET / HTTP/1.1\r\nHost: stravaframe.local\r\n\r\n") == REQUEST_READY);
  assert(state("GET / HTTP/1.1\r\nHost: stravaframe.local\r\n") == REQUEST_INCOMPLETE);
  assert(state("POST /a HTTP/1.1\r\nContent-Length: 3\r\n\r\nab") == REQUEST_INCOMPLETE);
  assert(state("POST /a HTTP/1.1\r\nContent-Length: 3\r\n\r\nabc") == REQUEST_READY);
  assert(state("POST /a HTTP/1.1\r\ncontent-length: 2048\r\n\r\n") == REQUEST_INCOMPLETE);
  assert(state("POST /a HTTP/1.1\r\nContent-Length: 2049\r\n\r\n") == REQUEST_TOO_LARGE);
  assert(state("POST /a HTTP/1.1\r\nContent-Length: 99999999999999999999\r\n\r\n") == REQUEST_TOO_LARGE);
  assert(state("POST /a HTTP/1.1\r\nContent-Length: -1\r\n\r\n") == REQUEST_BAD);
  assert(state("POST /a HTTP/1.1\r\nContent-Length: 1\r\nContent-Length: 1\r\n\r\na") == REQUEST_BAD);
  assert(state("POST /a HTTP/1.1\r\nTransfer-Encoding: chunked\r\n\r\n") == REQUEST_BAD);
  assert(state("POST /a HTTP/1.1\r\nContent-Type: Multipart/form-data\r\n\r\n") == REQUEST_BAD);
  assert(state("GET / HTTP/1.1\r\nno colon\r\n\r\n") == REQUEST_BAD);
  assert(state("GET / HTTP/1.1\r\nA: b\nContent-Length: 9\r\n\r\n") == REQUEST_BAD);
  assert(state(std::string(MAX_REQUEST_HEAD, 'a')) == REQUEST_TOO_LARGE);

  // Only the upload route may announce a large body, and it is judged before the body arrives.
  const std::string upload = "POST /api/update/upload HTTP/1.1\r\n";
  RequestSize size;
  const std::string head = upload + "Content-Length: 1000000\r\n\r\n";
  assert(requestState((head + "ab").data(), head.size() + 2, &size) == REQUEST_UPLOAD);
  assert(size.head == head.size() && size.body == 1000000);
  assert(state(upload + "Content-Length: 1000000\r\n") == REQUEST_INCOMPLETE);
  assert(state(upload + "Content-Length: 3145728\r\n\r\n") == REQUEST_UPLOAD);
  assert(state(upload + "Content-Length: 3145729\r\n\r\n") == REQUEST_TOO_LARGE);
  assert(state(upload + "\r\n") == REQUEST_BAD);
  assert(state(upload + "Content-Length: 9\r\nTransfer-Encoding: chunked\r\n\r\n") == REQUEST_BAD);
  assert(state("POST /api/update/uploads HTTP/1.1\r\nContent-Length: 2049\r\n\r\n") == REQUEST_TOO_LARGE);
  assert(state("POST /api/settings HTTP/1.1\r\nContent-Length: 2049\r\n\r\n") == REQUEST_TOO_LARGE);

  assert(headerValue("GET / HTTP/1.1\r\nHOST:  stravaframe.local \r\n\r\n", "host") == "stravaframe.local");
  assert(headerValue("GET / HTTP/1.1\r\nX-Host: a\r\nCookie: stravaframe=1\r\n\r\n", "host") == "");
  assert(headerValue("GET / HTTP/1.1\r\nX-Host: a\r\nCookie: stravaframe=1\r\n\r\n", "cookie") == "stravaframe=1");

  assert(hostAllowed("stravaframe.local", "10.0.0.5"));
  assert(hostAllowed("STRAVAframe.local:80", "10.0.0.5"));
  assert(hostAllowed("10.0.0.5", "10.0.0.5"));
  assert(hostAllowed("192.168.4.1", "0.0.0.0"));
  assert(!hostAllowed("evil.example", "10.0.0.5"));
  assert(!hostAllowed("stravaframe.local.evil.example", "10.0.0.5"));
  assert(!hostAllowed("", "10.0.0.5"));

  assert(originAllowed("", "stravaframe.local"));
  assert(originAllowed("http://stravaframe.local", "stravaframe.local"));
  assert(!originAllowed("http://evil.example", "stravaframe.local"));
  assert(!originAllowed("null", "stravaframe.local"));
  assert(!originAllowed("https://stravaframe.local", "stravaframe.local"));

  assert(cookieValue("stravaframe=abc", "stravaframe") == "abc");
  assert(cookieValue("a=1; stravaframe=abc; b=2", "stravaframe") == "abc");
  assert(cookieValue("xstravaframe=abc", "stravaframe") == "");
  assert(cookieValue("", "stravaframe") == "");

  assert(constantTimeEquals("abc", "abc", 3));
  assert(!constantTimeEquals("abc", "abd", 3));

  assert(urlEncode("aZ9-_.~") == "aZ9-_.~");
  assert(urlEncode("a&b=c d") == "a%26b%3Dc%20d");
  assert(validShoeLimits("") && validShoeLimits("g123=800") && validShoeLimits("g123=50,g456=5000"));
  for (const char *bad : {"g123", "=800", "g123=", "g123=49", "g123=5001", "g123=8e2", "g123=800,", ",g123=800",
                          "g 1=800", "g1=99999999999", "g1=800,g1=600"}) {
    assert(!validShoeLimits(bad));
  }
  puts("settings logic: OK");
}
