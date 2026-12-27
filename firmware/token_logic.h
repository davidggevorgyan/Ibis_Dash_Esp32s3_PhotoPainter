#pragma once

#include <string.h>

// Whether a token reply is worth caching. cacheSize includes the terminator.
inline bool usableAccessToken(bool parsed, const char *token, size_t cacheSize) {
  if (!parsed || !token) return false;
  const size_t length = strlen(token);
  return length > 0 && length < cacheSize;
}
