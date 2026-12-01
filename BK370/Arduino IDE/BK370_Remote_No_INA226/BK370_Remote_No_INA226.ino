#define BK370_HOME_WIFI_SSID ""      // Назва домашнього Wi-Fi 2,4 ГГц
#define BK370_HOME_WIFI_PASSWORD ""  // Пароль домашнього Wi-Fi
#include <BK370Carriage.h>

void setup() { bk370::begin<2, false>(); }
void loop() { bk370::tick<2, false>(); }
