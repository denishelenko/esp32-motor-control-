# Shared cable runtime — experimental branch

- Uses the current Main and Remote firmware profiles, with a synchronized mode setup and acknowledgement.
- Common centre marks, manually reposition into the assigned zones with encoders powered and drives stopped.
- Cable length from existing track settings. 0.5 m from both ends and a 1 m central gap, measured at wheel centres.
- Presets 5, 7.5, 10, 15 km/h. 20 is rejected by the server and capped in the drive.
- Programs operate in each local half. Link off: selected carriage only. Link on: both receive the same program; START uses the selected carriage's program. Global STOP affects both.
- A conservative odometry gap and telemetry-age interlock is included. This is not a certified collision avoidance system: wheel slip, body overhang, braking distance and main-loop stalls require physical validation. Do not test both carriages on one cable until verified.
- The paired crossing button is intentionally locked; the crossing state machine and independent range feedback are not yet integrated.
- Existing legacy shared profiles are kept. Flash matching Main/Remote versions for this experiment. No changes to motor wiring, battery limits, OTA names or the approved Lucide sync control.
