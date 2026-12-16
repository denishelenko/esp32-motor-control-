#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include "MainOtaSettings.h"

namespace bldc {
inline bool validDeviceName(const String &name) {
  if (!name.length() || name.length() > 63 || name[0] == '-' || name[name.length()-1] == '-') return false;
  for (size_t i = 0; i < name.length(); ++i) {
    const char c = name[i];
    if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  }
  return true;
}
inline String loadDeviceName(const char *fallback,bool /*keepSaved*/=false) {
  Preferences prefs;
  const bool opened = prefs.begin("bldc-id", false);
  const String saved = opened ? prefs.getString("hostname", "") : String();
  String name = String(BLDC_DEVICE_NAME);

  // Explicit name takes priority.
  if (!validDeviceName(name)) name = saved;
  if (!validDeviceName(name)) name = fallback;

  if (opened) {
    if (name != saved && !prefs.putString("hostname", name)) {
      Serial.println("[OTA] Identity NVS write failed");
    }
    prefs.end();
  } else {
    Serial.println("[OTA] Identity NVS unavailable");
  }
  return name;
}
}
