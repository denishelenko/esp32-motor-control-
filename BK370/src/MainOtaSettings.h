#pragma once

// Shared Wi-Fi and OTA settings for all profiles.
#define BK370_HOME_WIFI_SSID "Motor_Control"
#define BK370_HOME_WIFI_PASSWORD "motoresp32"
#define BK370_OTA_PASSWORD ""

// First boot only; keep empty to retain the role's legacy default.
#ifndef BK370_DEVICE_NAME
#ifdef BK370_DEVICE_NAME_TOKEN
#define BK370_STRINGIFY_IMPL(x) #x
#define BK370_STRINGIFY(x) BK370_STRINGIFY_IMPL(x)
#define BK370_DEVICE_NAME BK370_STRINGIFY(BK370_DEVICE_NAME_TOKEN)
#else
#define BK370_DEVICE_NAME ""
#endif
#endif
