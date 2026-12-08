# AS5600 manual calibration

Base: 5ebdcb23329d2bae42e7fbbe6ab4d81147aa8b03. Separate diagnostic firmware; normal main/remote profiles remain unchanged.
GPIO10 SDA, GPIO11 SCL, 3.3V, GND; DIR to GND; OUT and PGO unused. I2C1 (Wire1), 100 kHz, address 0x36. INA226 wiring on GPIO8/9 remains untouched. This diagnostic profile does not sample INA226, enable motors or send ESP-NOW motion commands. Disconnect motor power and secure carriage before manually rotating the wheel. Do not use this profile for powered movement.

From BK370:
- `pio run -e as5600_calibration_ota` builds.
- `pio run -e as5600_calibration_ota -t upload` uploads to the configured main host.
- USB alternative: `pio run -e as5600_calibration -t upload --upload-port COMx`.
- Connect to AP BK370-AS5600 (existing configured AP password), open http://192.168.4.1/ . OTA profile also joins configured home Wi-Fi; saved hostname retained. OTA requires configured password.
- Press software zero, rotate wheel one complete revolution slowly, compare AS5600 and M1/M2. Enter actual number of revolutions. AS5600 has 4096 raw codes per magnet turn; one wheel turn equals 4096 only with a 1:1 magnet mounting. Travel estimate assumes 1:1 and no slip.
- Sampling task nominal delay 10 ms; actual interval depends on I2C and scheduling. A wrap is unambiguous only when motion is less than 180 degrees between consecutive valid samples. Bad magnet status, missing data or gap >50 ms invalidates accumulated measurement; zero again. Fast rotation can alias and is not qualified by this test.
- No AS5600 configuration/OTP writes. No change to normal motor feedback or position control. Microphone not enabled.
- Host test: `g++ -std=c++17 -Wall -Wextra -Werror -Isrc tests/as5600_tracker.cpp -o as5600_test && ./as5600_test`.
- Restore normal firmware using existing main_ota or USB profile after calibration. Full ESP32 build and physical sensor validation required.
