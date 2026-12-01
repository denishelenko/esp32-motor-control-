#define BK370_HOME_WIFI_SSID "Motor_Control"      // Назва домашнього Wi-Fi 2,4 ГГц
#define BK370_HOME_WIFI_PASSWORD "motoresp32"  // Пароль домашнього Wi-Fi
#define BK370_OTA_PASSWORD ""  // Пароль OTA: 12–64 латинські літери, цифри, . _ -
#include <BK370Carriage.h>

void setup() { bk370::begin<2, false>(); }
void loop() { bk370::tick<2, false>(); }
