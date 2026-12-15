# BLDC — ESP32-S3 N16R8

Standalone BLDC firmware with the Fold web UI. The source was originally adapted from BK370 at bbc6a54 and the last generated-source BLDC revision was 76be2ce. The BLDC project no longer reads or generates files from another firmware directory, and does not require Git history to compile.

## First USB upload

Copy `secrets.example.h` to `secrets.local.h` inside BLDC and set your Wi-Fi and OTA credentials. For existing installations, the repository-root secrets.local.h is an optional fallback; local BLDC credentials take precedence.

From BLDC/:

```powershell
python usb_upload.py main_ota --port COM11 --name motor-control
```

The explicit name is saved to the BLDC-specific NVS namespace bldc-id. Later OTA builds retain the saved name unless an explicit name is configured. The default main hostname is motor-control. Use a unique hostname if another device is already online with that name.

```powershell
pio run -e main_ota
pio run -e main_ota -t upload --upload-port motor-control.local
```

Profiles: main (AP), main_ota (home Wi-Fi), main_usb (AP via USB), main_ota_usb (home Wi-Fi via USB). The USB script retains the framework dependency check and skips OTA authentication while using esptool.

## Hardware and behavior

- ESC 4/5, central encoder A42/B41, Matek SDA8/SCL9, servo 1, LED MOSFET 40, green 39, red 2, NC limit inputs 18/21.
- Central measuring wheel 23 mm / 100 effective counts per turn. One PI speed feedback loop, one common throttle command. No independent motor RPM or wheel slip measurement.
- DShot scale: 0 = STOP, 1% = 80, 100% = 1000. Adjustable ceiling 0–100%, default 80% (DShot 814), settings reset on reboot. Change while stationary. Speed presets and acceleration profile retained.
- NC limit switches disabled by default; disconnected pins are ignored. When enabled, an open loop stops and latches; automatic physical endpoint calibration is not implemented. No automatic restart.
- Motion remains locked by default (BLDC_ENABLE_MOTION=0) until bench calibration; BLDC_REFERENCE_KMH must be measured before enabling. Verify stop distance and ESC direction. DShot 0 requests stop; it does not guarantee active braking.
- Matek INA228/238 R0002; 8.192 A software threshold. 6S voltage thresholds provisional; hardware BMS required.
- Local WebSocket UI and Main OTA retained. BLDC Remote not validated/implemented; existing pair UI compatibility is not a validated two-node system.
- `src/` and `boards/` are tracked. `.pio/`, legacy `.generated/`, local credential headers and temporary USB configuration files are ignored. Edit `src/` directly.
- Previous generated version built successfully on the user's machine. This standalone migration has not yet been compiled or hardware-tested here. `previews/BLDC_Fold.html` is an offline mock of the UI, not connected to hardware.
