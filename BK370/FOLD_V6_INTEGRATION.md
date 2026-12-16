# Fold Compact V6 — firmware integration

Source: Fold v1–v6 browser prototypes, production WebUi.h at f4211c1ffedf3bcd357031f84f9ee062d70b91df.

- Production WebSocket remains connected to actual ESP32 telemetry. No demo simulator is embedded.
- Compact Fold layout, larger controls, collapsible calibration, logs below motion controls, identical markers and point target; unknown coordinates are not rendered as measured positions.
- One STOP sends the existing emergency-stop command to both nodes. Server protections are retained.
- Dual runtime BK370 (INA226) negotiates shared mode after both nodes are online and stationary; no autonomous movement on boot. Split toggle never disables shared mode. Enabling split explicitly requests the existing guarded alignment sequence; both physical references are required. Alignment is capped at 0.50 m/s (1.8 km/h), while the existing dynamic gap guard remains active. Mirror selection remains available before linking. Inner/outer zone reference marks in split mode use real configured geometry.
- Recording stores completed target points in browser memory, playback sends discrete targets with telemetry and safety checks. It is not raw PWM/jog replay or a timed choreography. Changing references or configuration requires a fresh recording.
- IMPORTANT: ordinary shared travel still uses the existing fixed safety zones and 15 km/h maximum. Unrestricted full-cable dynamic peer-relative motion, 20 km/h on a common cable, and near-contact movement are NOT implemented. The V6 demonstration's synthetic clearance cannot be copied to hardware. Actual endpoint clearance and braking reserves remain visible and enforced. Do not infer validated physical safety from demo tests.
- Both nodes must be rebuilt from this commit (radio magic changed). Verify build and test with wheels raised, then independently on the cable. Verify STOP and reconnect before any two-carriage runs. No physical tests performed here.
