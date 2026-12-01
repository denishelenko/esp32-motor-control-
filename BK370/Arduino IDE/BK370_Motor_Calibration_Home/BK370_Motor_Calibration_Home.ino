#define BK370_OTA_PASSWORD ""  // Впишіть пароль OTA: 12–64 латинські літери, цифри, . _ -
#include <MotorCalibration.h>

constexpr char HOME_WIFI_SSID[] = "Motor_Control";
constexpr char HOME_WIFI_PASSWORD[] = "motoresp32";

constexpr bool CALIBRATE_CARRIAGE_2 = false;
bk370::MotorCalibration calibration(CALIBRATE_CARRIAGE_2);

void setup() { calibration.begin(HOME_WIFI_SSID, HOME_WIFI_PASSWORD); }
void loop() { calibration.tick(); }
