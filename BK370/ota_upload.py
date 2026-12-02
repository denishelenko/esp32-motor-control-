"""Use the local OTA password; never store auth in platformio.ini."""
from pathlib import Path
import re
from SCons.Script import COMMAND_LINE_TARGETS

Import("env")
if env.GetProjectOption("upload_protocol") == "espota":
    settings = Path(env.subst("$PROJECT_DIR")).resolve().parent / "secrets.local.h"
    def value(key):
        if not settings.is_file():
            return ""
        match = re.search(r'^\s*#define\s+' + key + r'\s+"([^"\r\n]*)"',
                          settings.read_text(encoding="utf-8"), re.MULTILINE)
        return match.group(1) if match else ""
    old_password = value("BK370_OTA_UPLOAD_PASSWORD")
    new_password = value("BK370_OTA_PASSWORD")
    password = old_password or new_password
    pattern = r"[A-Za-z0-9._-]{1,64}" if old_password else r"[A-Za-z0-9._-]{12,64}"
    if re.fullmatch(pattern, password) and re.fullmatch(r"[A-Za-z0-9._-]{12,64}", new_password):
        env.Append(UPLOAD_FLAGS=["--auth=" + password])
    elif "upload" in COMMAND_LINE_TARGETS:
        raise RuntimeError("Set BK370_OTA_PASSWORD (or old BK370_OTA_UPLOAD_PASSWORD) in secrets.local.h: new password 12–64 letters, digits, . _ -")
