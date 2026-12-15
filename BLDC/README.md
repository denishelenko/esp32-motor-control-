# BLDC — experimental Main / Main OTA
Source snapshot: BK370 at bbc6a54aa771b225e121d151f924663b766f6292 (feature/bk370-shared-cable-runtime). No BK370 or BLDC_FPV files changed.
Build: `pio run -d BLDC -e main` or `pio run -d BLDC -e main_ota`. USB build: main_usb. Use a full Git checkout with root secrets.local.h from secrets.example.h.
Motion is disabled by default; build and bench verification are mandatory before firmware upload. No physical tests or compilation have been performed.
- GPIO: ESC 4/5, central encoder A42/B41, Matek SDA8/SCL9, servo 1, LED MOSFET 40, green 39, red 2, NC limit inputs 18/21 (INPUT_PULLUP).
- 23 mm / 100 actual counts per turn, 1383.956 counts/m; PCNT A rising edge by default. Verify exactly 100 on a physical revolution.
- Same DShot magnitude on both ESC channels; reversed physical rotation is configurable. One speed feedback loop; no independent motor RPM or wheel slip measurement. DShot 0 requests stop, not guaranteed braking.
- NC opening stops both ESC channels and latches an interlock. Opening may be a broken wire; no automatic edge coordinate or automatic restart. Close both switches and explicitly establish a physical reference before resuming.
- 500 ms minimum zero interval before reversal plus direction command frames and settling; actual reversal may take longer.
- Matek INA228/238 R0002, addresses 0x45/0x44/0x41; ESC feed only. 8.192 A is a software threshold, not sensor saturation.
- Latest BK370 Fold UI and WebSocket/OTA reused. Local state exposes central encoder and limit mask. Radio protocol isolated from BK370; no BLDC remote profile yet. Dual-node features not validated.
- BLDC_ENABLE_MOTION=0, reference speed unknown, 15% provisional duty cap. Verify hardware, direction, current, stop distance and effective wheel circumference on a restrained bench before enabling. No assumption of safe stopping at a physical switch.
- 6S voltage thresholds are provisional; software undervoltage policy remains disabled as in source BK370. Hardware BMS is required.

Offline preview: `previews/BLDC_Fold.html` is extracted from the firmware WebUi.h, with mock telemetry, no WebSocket connection or hardware commands. Download and open locally. It is not a hardware test.
