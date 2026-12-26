#pragma once
#include <Arduino.h>

// The display must already be initialised.
void qrScreenShow(const String &qrText, const String &line1, const String &line2, const String &line3,
                  const String &line4 = String());
