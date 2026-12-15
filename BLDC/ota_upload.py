"""Use the same OTA password for the firmware and the uploader."""
from pathlib import Path
import re
from SCons.Script import COMMAND_LINE_TARGETS

Import("env")
if env.GetProjectOption("upload_protocol") == "espota":
    root = Path(env.subst("$PROJECT_DIR")).resolve()
    settings = root / "secrets.local.h"
    if not settings.is_file():
        settings = root.parent / "secrets.local.h"
    source = settings.read_text(encoding="utf-8-sig") if settings.is_file() else ""
    match = re.search(r'^\s*#define\s+MC_OTA_PASSWORD\s+"([^"\r\n]*)"', source, re.MULTILINE)
    password = match.group(1) if match else ""
    if re.fullmatch(r"[A-Za-z0-9._-]{12,64}", password):
        env.Append(UPLOAD_FLAGS=["--auth=" + password])
    elif "upload" in COMMAND_LINE_TARGETS:
        raise RuntimeError("Set MC_OTA_PASSWORD in secrets.local.h: 12-64 letters, digits, dot, underscore or hyphen")
