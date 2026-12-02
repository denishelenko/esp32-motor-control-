#if __has_include("../../../secrets.local.h")
#include "../../../secrets.local.h"
#elif __has_include("secrets.local.h")
#include "secrets.local.h"
#else
#error Create secrets.local.h from secrets.example.h in repository root
#endif
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>

// Wi-Fi credentials are loaded from secrets.local.h.
constexpr char HOME_WIFI_SSID[] = GAN_HOME_WIFI_SSID;
constexpr char HOME_WIFI_PASSWORD[] = GAN_HOME_WIFI_PASSWORD;

#define SINGLE_CARRIAGE_HOME_WIFI
#include "../../Arduino IDE/1_Carriage_WebSite/ESP32S3/ESP32S3.ino"
