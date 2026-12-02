"""Supply the shared OTA password only for network uploads."""
from pathlib import Path
import re
from SCons.Script import COMMAND_LINE_TARGETS

Import("env")

if env.GetProjectOption("upload_protocol") == "espota":
    settings = Path(env.subst("$PROJECT_DIR")) / "src/MainOtaSettings.h"
    match = re.search(r'^\s*#define\s+BK370_OTA_PASSWORD\s+"([^"\r\n]*)"',
                      settings.read_text(encoding="utf-8"), re.MULTILINE)
    if match and re.fullmatch(r"[A-Za-z0-9._-]{12,64}", match.group(1)):
        env.Append(UPLOAD_FLAGS=["--auth=" + match.group(1)])
    elif "upload" in COMMAND_LINE_TARGETS:
        raise RuntimeError(f"Set BK370_OTA_PASSWORD in {settings} (12–64 letters, digits, . _ -)")
