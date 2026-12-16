"""Use headers from the installed Arduino ESP32 core for every compile unit."""
from pathlib import Path

Import("env")

core_dir = env.PioPlatform().get_package_dir("framework-arduinoespressif32")
if not core_dir:
    raise RuntimeError("Arduino ESP32 framework package not found")
libraries = Path(core_dir) / "libraries"
required = {
    "Network": ("Network.h",),
    "WiFi": ("WiFi.h",),
    "NetworkClientSecure": ("NetworkClientSecure.h", "WiFiClientSecure.h"),
    "ESPmDNS": ("ESPmDNS.h",),
    "FS": ("FS.h",),
    "WebServer": ("WebServer.h",),
    "Wire": ("Wire.h",),
    "Update": ("Update.h",),
    "ArduinoOTA": ("ArduinoOTA.h",),
    "Preferences": ("Preferences.h",),
}
paths = []
for name, headers in required.items():
    src = libraries / name / "src"
    missing = [header for header in headers if not (src / header).is_file()]
    if missing:
        raise RuntimeError(f"Arduino ESP32 framework: {src} missing {', '.join(missing)}")
    paths.append(str(src))

# Explicit lib_deps link the libraries; global paths also cover WebSockets' own sources.
env.AppendUnique(CPPPATH=paths)
print("BLDC: Arduino ESP32 framework headers verified")
