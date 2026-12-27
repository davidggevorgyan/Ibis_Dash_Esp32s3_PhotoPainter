#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>

#include "activity_logic.h"

// The calls to Strava. Both verify the server certificate.

// Exchanges the refresh token for an access token shorter than maxSize.
bool stravaRefreshToken(const String &clientId, const String &clientSecret, const String &refreshToken,
                        size_t maxSize, String &accessToken, long &expiresIn);

// Reads one page of activities into doc. Returns 200, the HTTP error, or -1.
int stravaReadActivities(const String &accessToken, long after, long before, int perPage, int page,
                         JsonDocument &doc);

Activity activityFrom(JsonObject json);
