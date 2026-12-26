#pragma once
#include <Arduino.h>

bool authHasPassword();
bool authSetPassword(const String &password);       // false if passwordOk fails
bool authCheckPassword(const String &password);
String authNewSetupCode();                          // 6 digits, kept in RAM, valid for 10 min
bool authCheckSetupCode(const String &code);
String authStartSession();                          // 32 hex chars, one session, 30 min idle
bool authSessionValid(const String &token);
void authEndSession();
int authLockedFor();                                // seconds, 0 if a try is allowed
void authForget();
