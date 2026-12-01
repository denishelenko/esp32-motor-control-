"""Read the OTA password from the sketch being built."""

from pathlib import Path
import re

Import("env")

project = Path(env.subst("$PROJECT_DIR"))
profile = env["PIOENV"]
if profile.startswith("motor_calibration_home"):
    role = "BK370_Motor_Calibration_Home"
else:
    role = "BK370_Main" if profile.startswith("main_") else "BK370_Remote"
    if "no_ina226" in profile:
        role += "_No_INA226"
settings = project / "Arduino IDE" / role / f"{role}.ino"

match = re.search(r'^\s*#define\s+BK370_OTA_PASSWORD\s+"([^"\r\n]*)"', settings.read_text(encoding="utf-8"), re.MULTILINE)
if not match or not re.fullmatch(r"[A-Za-z0-9._-]{12,64}", match.group(1)):
    raise RuntimeError(f"Set BK370_OTA_PASSWORD in {settings} to 12-64 letters, digits, dot, underscore or hyphen")

env.Append(UPLOAD_FLAGS=["--auth=" + match.group(1)])
