"""Pass the same local OTA password to PlatformIO's espota uploader."""

from pathlib import Path
import re

Import("env")

settings = Path(env.subst("$PROJECT_DIR")) / "src" / "ota_settings.local.h"
if not settings.is_file():
    raise RuntimeError(f"Create {settings} and set OtaPassword before using an OTA profile")

match = re.search(r'constexpr\s+char\s+OtaPassword\s*\[\s*\]\s*=\s*"([^"\r\n]*)"\s*;', settings.read_text(encoding="utf-8"))
if not match or not re.fullmatch(r"[A-Za-z0-9._-]{12,64}", match.group(1)):
    raise RuntimeError("Set OtaPassword in src/ota_settings.local.h to 12-64 letters, digits, dot, underscore or hyphen")

env.Append(UPLOAD_FLAGS=["--auth=" + match.group(1)])
