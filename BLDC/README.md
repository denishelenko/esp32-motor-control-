# BLDC — ESP32-S3 N16R8

Standalone BLDC firmware with the Fold web UI. The source was originally adapted from BK370 at bbc6a54 and the last generated-source BLDC revision was 76be2ce. The BLDC project no longer reads or generates files from another firmware directory, and does not require Git history to compile.

## First USB upload

Use the shared `secrets.local.h` in the repository root for all motor projects. BLDC ignores any copy inside its own folder.

From BLDC/:

```powershell
python usb_upload.py main_ota --port COM11 --name motor-control
```

The explicit name is saved to the BLDC-specific NVS namespace bldc-id. Later OTA builds retain the saved name unless an explicit name is configured. The default main hostname is motor-control. Use a unique hostname if another device is already online with that name.

```powershell
pio run -e main_ota
pio run -e main_ota -t upload --upload-port motor-control.local
```

The only PlatformIO profile is main_ota (home Wi-Fi). Initial USB flashing is available through usb_upload.py. The USB script retains the framework dependency check and skips OTA authentication while using esptool.

## Hardware and behavior

- ESC 4/5, central encoder A42/B41, Matek SDA8/SCL9, servo 1, LED MOSFET 40, green 39, red 2, NC limit inputs 18/21.
- Central measuring wheel 23 mm / 100 effective counts per turn. One PI speed feedback loop, one common throttle command. No independent motor RPM or wheel slip measurement.
- DShot scale: 0 = STOP, 1% = 80, 100% = 1000. Adjustable ceiling 0–100%, default 80% (DShot 814), settings reset on reboot. Change while stationary. Speed presets and acceleration profile retained.
- NC limit switches disabled by default; disconnected pins are ignored. When enabled, an open loop stops and latches; automatic physical endpoint calibration is not implemented. No automatic restart.
- No maximum-speed calibration or BLDC_REFERENCE_KMH is required. Motion is enabled by default (BLDC_ENABLE_MOTION=1); an explicit local override of 0 still locks it. The PI loop uses central encoder speed in m/s, without full-throttle speed feed-forward. Existing speed presets are configured upper limits, not measured motor capability. Encoder geometry, positional marks, power/ESC readiness, watchdogs and endpoint checks remain required where applicable. Verify ESC direction and stopping distance on a restrained bench. DShot 0 requests stop, not guaranteed active braking.
- Matek INA228/238 R0002; 8.192 A software threshold. 6S voltage thresholds provisional; hardware BMS required.
- Local WebSocket UI and Main OTA retained. BLDC Remote not validated/implemented; existing pair UI compatibility is not a validated two-node system.
- `src/` and `boards/` are tracked. `.pio/`, legacy `.generated/`, local credential headers and temporary USB configuration files are ignored. Edit `src/` directly.
- Previous generated version built successfully on the user's machine. This standalone migration has not yet been compiled or hardware-tested here. `previews/BLDC_Fold.html` is an offline mock of the UI, not connected to hardware.

Wi-Fi diagnostics: `pio device monitor --port COM11 --baud 115200`, then press RESET/EN. Boot reports STA/AP, SSID, connection status and disconnect reason every 5 seconds until an IP is obtained. Local BLDC ignores all fixed MAC settings by default (BLDC_ENABLE_RADIO=0), even if legacy addresses are present. ESP-NOW is opt-in via BLDC_ENABLE_RADIO=1 and requires both BLDC_MAIN_MAC and BLDC_REMOTE_MAC in bldc.local.h. Radio identity mismatch blocks operation only in that opt-in profile; network diagnostics remain available. The optional motion lock is independent of speed calibration.

The speed loop retains existing PI gains and DShot slew limits. They have not been tuned on the actual BLDC hardware. Independent wheel tests are disabled. The legacy referenceCps log field is zero (no reference speed).

Local LED control (BLDC_ENABLE_RADIO=0): no fixed MAC or K2 dependency. Manual red/green/strobe commands bypass motion leases, pair state and path playback; pressing a mode unmutes the LEDs and disables servo auto-strobe until explicitly enabled again. Servo auto-cycle remains a separate control. Overcurrent protection still stops the ESC and servo but does not suppress LEDs. Critical battery shutdown/deep sleep still turns outputs off. Web status reports commanded GPIO levels (not measured voltage). Green is initialized immediately at boot.

Manual left/right jog: raw DShot ceiling 100 for the first 500 ms of a press and at least 500 ms after the first nonzero output in the requested direction, then 200 while held. The normal speed PI, global DShot ceiling, position limits and feedback protections remain active, so actual output may be lower. Heartbeat refreshes do not restart the timer. Release requests DShot 0. Automatic travel unchanged.

Single carriage is the default build (BLDC_ROLE=0), with no K2 handshake or fixed MAC. Central feedback is supervised once, not as separate motor encoders. Missing/reversed progress stops the current command without latching an individual encoder fault; hardware encoder read errors and physical limits remain protected. Automatic travel uses a continuous distance envelope down to zero with a desired 20% braking zone; the measured stopping model may require earlier braking. No post-stop creep in local mode. The first nonzero throttle command is DShot 80. Legacy fields remain for protocol compatibility. Hardware braking and startup require bench verification.
