#include <MainOtaSettings.h>
#include <MotorCalibration.h>

constexpr bool CALIBRATE_CARRIAGE_2 = false;
bk370::MotorCalibration calibration(CALIBRATE_CARRIAGE_2);

void setup() {
#ifdef BK_HOME_WIFI
  calibration.begin(MC_HOME_SSID, MC_WIFI_PASSWORD);
#else
  calibration.begin();
#endif
}
void loop() { calibration.tick(); }
