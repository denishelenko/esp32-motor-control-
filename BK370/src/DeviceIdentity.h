#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "MainOtaSettings.h"

namespace bk370 {
inline bool validDeviceName(const String &name) {
  if (!name.length() || name.length() > 63 || name[0] == '-' || name[name.length()-1] == '-') return false;
  for (size_t i = 0; i < name.length(); ++i) {
    const char c = name[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  }
  return true;
}
inline String loadDeviceName(const char *fallback) {
  Preferences prefs;
  const bool opened = prefs.begin("bk370-id", false);
  String name = opened ? prefs.getString("hostname", "") : String();
  if (!validDeviceName(name)) {
    name = BK370_DEVICE_NAME;
    if (!validDeviceName(name)) name = fallback;
    if (opened && !prefs.putString("hostname", name)) Serial.println("[OTA] Identity NVS write failed");
  }
  if (opened) prefs.end();
  else Serial.println("[OTA] Identity NVS unavailable");
  return name;
}
}
