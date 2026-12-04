# BK370 — cumulative update

Base GitHub tree: `8e0736e4285516ed7e82bea5cae63b4f62c19964` (main, checked 2026-12-04).
This ZIP is a cumulative file overlay, not a clone or git bundle. Copy `BK370/` into the repository root, confirm replacements. Do not delete the existing `.git` or `secrets.local.h`. No secret files are supplied. Includes the preceding uninstalled saturation-balancing change.

## Changes

- Main / Remote: speed sampling at nominal 20 ms, normal PWM update remains 10 ms; timing is not hard real-time. Position deadband 2 mm. Balance runs from the first samples, including final creep; the saturation reference is reset during creep. Saturation reference switch is confirmed before changing motor. No encoder re-zeroing during motion.
- Calibration: independent reference speed reads the same per-motor `maxCountsPerSecond`, `countsPerMeter`, `countsPerWheelTurn` settings as main. Unmeasured constants are not invented. Existing settings remain nominal until measured. Fractional turns, existing stand confirmation and power guards preserved.
- Main / Single, Manual calibration: two individual wheel tests. Selected wheel turns once forward and returns to its original encoder count. The other wheel stays stopped. Verify on a secured stand with wheels lifted. The stand firmware keeps its regular calibration controls.
- `/logs2`: last accepted motion command (local carriage), startup first 2 s at nominal 20 ms, last 60 s of body at 500 ms, tail approximately 2 s at 20 ms, pre/post-stop snapshot and settle result. RAM/PSRAM, overwritten on next accepted motion, lost on reboot. Bounded buffer; long commands do not retain all 20 ms samples. Reports expose sensor validity and age, encoder-derived position, raw/relative ticks, speed, RPM, PWM, effective targets, PI, correction, saturation ref, current, voltage, min batch voltage, faults, stop reason, command and track geometry. Peak gap is relative to the command start, not absolute position accuracy.
- Download after stopping; chunked 12 CSV rows, boot/run verification. Main and remote each retain their own report; access remote at its own address (`carriage-01.local/logs2` in default OTA STA configuration or `192.168.5.1/logs2` in its AP). Custom hostnames require their actual address. GAN mixed remote is outside this update. If PSRAM allocation fails the page reports unavailability. Existing HTTP handling is synchronous; no hard real-time guarantee.
- No change to 8 A protection, 9 V cutoff, existing main low-battery policy or ESP-NOW packet layout. No independent absolute position sensor added.

## Applying the source ZIP manually

From the existing repository root, after extracting:

```powershell
git status --short
git diff --stat
git add BK370
git diff --cached --stat
git commit -m "feat(bk370): improve motor synchronization and add last-run diagnostics"
git push origin main
```

Review staged changes first; `git add BK370` stages any other local changes in that folder too. If your branch has diverged from the reviewed base, compare before replacing files. The manifest in `tests/results/git_blob_manifest.tsv` records the source ZIP blobs.

## PlatformIO

From BK370, compile before uploading:

```powershell
pio run -e motor_calibration_ota
pio run -e main_ota
pio run -e remote_ota
```

Use the actual configured profiles for the hardware. Shared variants: main_shared_ota / remote_shared_ota. Upload only on a safe stand or with the drive mechanically secured.

## Verification in the source ZIP

Host regression tests: motion sync, reference recovery, INA current latch, packet size, static OTA profiles, embedded JS syntax; new trace ring/CSV test; simulated saturation and 96 full-range cases. Worst simulated peak difference 8.545 cm across all 96 combinations, 6.557 cm at 20 ms/2 mm. Model uses independent first-order wheels and assumed friction/inertia, not a measured physical rope. Safety trip at 50 cm is not simulated in this full-range test. Actual hardware, full ESP32 compilation and HTTP/quick-button end-to-end testing were not performed. PlatformIO unavailable in test environment. Do not treat this as safety certification or a guarantee of absolute position.
