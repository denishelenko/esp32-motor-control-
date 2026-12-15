"""Flash BLDC over USB while retaining the selected Wi-Fi profile."""
import argparse
import configparser
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent


def usb_config(profile, port, name):
    config = configparser.ConfigParser(interpolation=None)
    config.read(ROOT / "platformio.ini", encoding="utf-8")
    if profile not in ("main", "main_ota"):
        raise ValueError("Choose main or main_ota")
    if not re.fullmatch(r"[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?", name):
        raise ValueError("Invalid name: use lowercase letters, digits and hyphens")
    section = config["env:" + profile]
    section["upload_protocol"] = "esptool"
    section["upload_port"] = port
    section["upload_flags"] = ""
    flags = section.get("build_flags", "${env.build_flags}")
    section["build_flags"] = flags + " -DBLDC_DEVICE_NAME_TOKEN=" + name
    return config


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", choices=["main", "main_ota"])
    parser.add_argument("--port", required=True, help="USB serial port, e.g. COM11")
    parser.add_argument("--name", default="motor-control", help="Persistent hostname")
    args = parser.parse_args()
    try:
        config = usb_config(args.profile, args.port, args.name)
    except ValueError as exc:
        parser.error(str(exc))
    pio = shutil.which("pio")
    command = [pio] if pio else [sys.executable, "-m", "platformio"]
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", suffix=".ini",
                                     prefix=".bldc_usb_", dir=ROOT, delete=False) as file:
        path = Path(file.name)
        config.write(file)
    try:
        child_env = os.environ.copy()
        # Do not let stale BK370 shell flags override this profile.
        child_env.pop("PLATFORMIO_BUILD_FLAGS", None)
        return subprocess.call(command + ["run", "-c", str(path), "-e", args.profile,
                                         "-t", "upload", "--upload-port", args.port], cwd=ROOT, env=child_env)
    finally:
        path.unlink(missing_ok=True)


if __name__ == "__main__":
    raise SystemExit(main())
