#include <cassert>
#include <cstdio>
#include <string>
#include "token_logic.h"

int main() {
  assert(usableAccessToken(true, "abc123", 256));
  assert(!usableAccessToken(false, "abc123", 256));  // cut-off or garbled reply
  assert(!usableAccessToken(true, "", 256));         // missing or empty
  assert(!usableAccessToken(true, nullptr, 256));

  // The cache needs room for the terminator: a cut-off token would be rejected later.
  assert(usableAccessToken(true, std::string(255, 'a').c_str(), 256));
  assert(!usableAccessToken(true, std::string(256, 'a').c_str(), 256));

  std::puts("token logic: all tests passed");
  return 0;
}
