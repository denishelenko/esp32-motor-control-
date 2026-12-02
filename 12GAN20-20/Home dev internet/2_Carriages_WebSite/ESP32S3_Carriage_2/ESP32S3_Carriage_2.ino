#if __has_include("../../../../secrets.local.h")
#include "../../../../secrets.local.h"
#elif __has_include("secrets.local.h")
#include "secrets.local.h"
#else
#error Create secrets.local.h from secrets.example.h in repository root
#endif
// Wi-Fi credentials are loaded from secrets.local.h.
constexpr char WIFI_SSID[] = GAN_HOME_WIFI_SSID;
constexpr char WIFI_PASSWORD[] = GAN_HOME_WIFI_PASSWORD;

#include "config.h"
#include "firmware_impl.h"
