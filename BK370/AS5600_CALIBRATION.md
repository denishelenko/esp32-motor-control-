# AS5600 manual calibration

Base: 5ebdcb23329d2bae42e7fbbe6ab4d81147aa8b03. Separate diagnostic firmware; normal main/remote profiles retain the existing default out-and-return wheel test.
GPIO10 SDA, GPIO11 SCL, 3.3V, GND; DIR to GND; OUT and PGO unused. I2C1 (Wire1), 100 kHz, address 0x36. INA226 wiring on GPIO8/9 remains untouched. This profile supports manual measurement and a guarded, single-wheel bench test. It samples INA226 on Wire, AS5600 on Wire1; no ESP-NOW motion or servo commands. Disconnect motor power for manual measurements. For motor tests secure the carriage off the cable, lift both wheels, connect INA226 and both motor encoders. Select the motor with the magnet, confirm bench setup, then choose one turn left or right. No automatic return. The motor encoder determines nominal one turn (calibrated counts if set, otherwise rounded nominal 409.2); AS5600 independently measures angular travel. Result may differ from 4096 due to calibration, coasting or mounting. Caps: 35% PWM, 3 A total / 500 ms, 10 V minimum measured supply, 8 s, 1.5 km/h measured overspeed, 800 ms browser heartbeat. Existing feedback faults stop the test. Loss of valid AS5600 data also stops it. OTA servicing disabled during a test. No guarantee of exact physical revolution.

From BK370:
- `pio run -e as5600_calibration_ota` builds.
- `pio run -e as5600_calibration_ota -t upload` uploads to the configured main host.
- USB alternative: `pio run -e as5600_calibration -t upload --upload-port COMx`.
- Connect to AP BK370-AS5600 (existing configured AP password), open http://192.168.4.1/ . OTA profile also joins configured home Wi-Fi; saved hostname retained. OTA requires configured password.
- Press software zero, rotate wheel one complete revolution slowly, compare AS5600 and M1/M2. Enter actual number of revolutions. AS5600 has 4096 raw codes per magnet turn; one wheel turn equals 4096 only with a 1:1 magnet mounting. Travel estimate assumes 1:1 and no slip.
- Sampling task nominal delay 10 ms; actual interval depends on I2C and scheduling. A wrap is unambiguous only when motion is less than 180 degrees between consecutive valid samples. Bad magnet status, missing data or gap >50 ms invalidates accumulated measurement; zero again. Fast rotation can alias and is not qualified by this test.
- No AS5600 configuration/OTP writes. Normal position control unchanged; existing wheel-test API defaults to its previous return-to-origin behavior. Microphone not enabled.
- Host test: `g++ -std=c++17 -Wall -Wextra -Werror -Isrc tests/as5600_tracker.cpp -o as5600_test && ./as5600_test`.
- Restore normal firmware using existing main_ota or USB profile after calibration. Full ESP32 build and physical sensor validation required.

Additional diagnostics: STATUS (MD/ML/MH), AGC and MAGNITUDE. No OTP writes. Motor testing requires full build and bench validation before use.

## CONF and live register diagnostics

At startup or POST `/encoder/reinit` (idle only), restart Wire1, read CONF 0x07/0x08, clear PM bits 1:0 and WD bit 13 only, and verify readback. Other defined configuration bits are preserved; no OTP/BURN write. `configBefore`, `configAfter`, `configVerified`, `powerMode`, `watchdog`, `initCount`, `configErrors` describe the latest initialization. `rawLive` is the current register even when magnet is absent; `raw` is the last valid tracked angle. Only verified CONF plus valid magnetic flags permit tracking and bench motion. `polls`/`pollAgeMs` distinguish active polling from age of last valid sample. AGC and MAGNITUDE are read using explicit separate register addresses. Reinit is not an electrical power cycle. If CONF is already normal and magnetic flags still fail, this change does not establish a hardware fault; compare with/without magnet and check the module supply.
