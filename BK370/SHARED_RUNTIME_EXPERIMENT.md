# Shared cable: paired passage (experimental)

The normal split-cable modes remain limited to 15 km/h. The special paired passage temporarily opens a restricted crossing corridor and is capped at 0.50 m/s (1.8 km/h) for initial testing. Both matching firmware builds are required; radio magic was incremented.

Sequence: arm and close both servos; K2 moves to the right staging position; K1 follows; both confirm quiet; K1 visits centre, opens and closes, returns; K1 moves 2 m left, then K2 starts the paired pass; both converge on a nominal 2 m centre-to-centre separation at -1 m and +1 m. Both cycle the servo at rest. K2 returns first, then K1. The next ordinary mode request first restores both carriages to separate zones; a second request starts that mode.

Distance is inferred from encoders. The 0.30 m clearance plus estimated body overhang, position uncertainty and braking distance are checked; a 200 ms telemetry watchdog and command acknowledgments gate motion. Servo travel is estimated, not independently sensed. A physical independent stop and verified braking distance/actual body dimensions are required for real tests. Test with wheels raised, then one carriage, before testing both. No guarantee against slip, reset or blocked control loop. Never run this experimental branch unattended.

Calibration: mark the actual same physical centre on each carriage separately, while the other carriage is clear; move each by hand with encoder power maintained into its own zone; then both must be quiet and ready. Do not mark the two different positions as the same centre. Stop/reconfigure only with both stopped. Do not disable shared mode while both are physically on the same cable.

Native phase/geometry checks are provided in tests/shared_pair_sequence.cpp. Full ESP32 build and physical measurements remain required.
