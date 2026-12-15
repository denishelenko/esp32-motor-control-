# BLDC — experimental Main / Main OTA
Source snapshot: BK370 at bbc6a54aa771b225e121d151f924663b766f6292 (feature/bk370-shared-cable-runtime). No BK370 or BLDC_FPV files changed.
Build: `pio run -d BLDC -e main` or `pio run -d BLDC -e main_ota`. USB builds: main_usb (AP) and main_ota_usb (home Wi-Fi + OTA). Use a full Git checkout with root secrets.local.h from secrets.example.h.
Motion is disabled by default; build and bench verification are mandatory before firmware upload. The user reported a successful firmware.bin build at 7619e3d; the subsequent OTA upload failed to resolve motor-control.local. Later changes have not been compiled or hardware-tested here.
- GPIO: ESC 4/5, central encoder A42/B41, Matek SDA8/SCL9, servo 1, LED MOSFET 40, green 39, red 2, NC limit inputs 18/21 (INPUT_PULLUP).
- 23 mm / 100 actual counts per turn, 1383.956 counts/m; PCNT A rising edge by default. Verify exactly 100 on a physical revolution.
- Same DShot magnitude on both ESC channels; reversed physical rotation is configurable. One speed feedback loop from the central encoder; the selected speed preset is also a measured-speed ceiling. No independent motor RPM or wheel slip measurement. DShot 0 requests stop, not guaranteed braking. Hardware and braking limits remain in force.
- Limit switches are disabled by default (BLDC_ENABLE_LIMIT_SWITCHES=0). Disconnected GPIO18/21 are ignored. When enabled after hardware verification, NC opening stops both ESC channels and latches an interlock. Opening may be a broken wire; automatic edge-coordinate correction is deferred until the switch geometry and fault policy are validated. No automatic restart.
- 500 ms minimum zero interval before reversal plus direction command frames and settling; actual reversal may take longer.
- Matek INA228/238 R0002, addresses 0x45/0x44/0x41; ESC feed only. 8.192 A is a software threshold, not sensor saturation.
- Latest BK370 Fold UI and WebSocket/OTA reused. Local state exposes central encoder and limit mask. Radio protocol isolated from BK370; no BLDC remote profile yet. Dual-node features not validated.
- BLDC_ENABLE_MOTION=0, reference speed unknown, 80% initial adjustable DShot ceiling (80–1000; 100% = 1000). Verify hardware, direction, current, stop distance and effective wheel circumference on a restrained bench before enabling. No assumption of safe stopping at a physical switch.
- 6S voltage thresholds are provisional; software undervoltage policy remains disabled as in source BK370. Hardware BMS is required.

Offline preview: `previews/BLDC_Fold.html` is extracted from the firmware WebUi.h, with mock telemetry, no WebSocket connection or hardware commands. Download and open locally. It is not a hardware test.

DShot scale: 0 = STOP; 1% = 80; 100% = 1000. A shared PI output is mapped monotonically from 0..1023 internal units. The physical throttle command is never above 1000. The Settings panel permits changing the common ceiling while stationary, within the compiled hard limit; range 0–100%, default 80% (DShot 814), RAM only, broadcast to all clients. Existing acceleration and start/finish/cruise speed settings remain. The separate bench motion lock and measured reference-speed requirement remain unchanged.

The DShot panel is the last panel inside Settings. A 0% ceiling inhibits motion; increasing the ceiling does not start motion.

Build dependency discovery: PlatformIO/main.cpp explicitly includes the Arduino ESP32 framework libraries used by the generated headers. The Arduino ESP32 built-in dependencies are explicit in `lib_deps`, including Networking, WiFi and NetworkClientSecure. `lib_ldf_mode = deep` scans conditional includes without evaluating preprocessor branches. `framework_deps.py` verifies framework headers and exports their include paths to all compilation units, including WebSockets. Run `pio run -e main_ota -t clean` before rebuilding after this change.

Build recovery (PowerShell, in BLDC/): `pio run -e main_ota -t clean`, then `pio run -e main_ota`. If an old dependency cache remains, delete only `.pio/build/main_ota` and `.pio/libdeps/main_ota` before rebuilding. No separate WiFi/TLS packages are required. The source generator checks the required local headers and does not recreate a redundant board directory.

First USB provisioning (from BLDC/): `pio run -e main_ota_usb -t upload --upload-port COM11`. This builds the home Wi-Fi profile and sets the default hostname to motor-control, unless explicitly overridden in local settings. After joining Wi-Fi, use `pio run -e main_ota -t upload --upload-port motor-control.local`. If mDNS does not resolve, use the device's actual IP address. Keep secrets.local.h and bldc.local.h private; .generated/ is disposable and ignored, edit overrides/ instead.
