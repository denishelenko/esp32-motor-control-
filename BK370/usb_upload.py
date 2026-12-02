"""Initial/recovery USB upload without duplicate PlatformIO environments."""
import argparse
import configparser
from pathlib import Path
import shutil
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent


def usb_config(profile, name=None):
    config = configparser.ConfigParser(interpolation=None)
    config.read(ROOT / "platformio.ini", encoding="utf-8")
    section = "env:" + profile
    if section not in config:
        raise ValueError(f"Unknown profile: {profile}")
    config["env"]["upload_protocol"] = "esptool"
    config["env"].pop("upload_flags", None)
    config["env"].pop("extra_scripts", None)
    config[section]["upload_protocol"] = "esptool"
    config[section]["upload_port"] = ""
    if name is not None:
        if not re.fullmatch(r"[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?", name):
            raise ValueError("Invalid device name: use lowercase letters, digits and hyphens")
        config[section]["build_flags"] += " -DBK370_DEVICE_NAME_TOKEN=" + name
    return config


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", help="Firmware environment, e.g. main_ota")
    parser.add_argument("--port", required=True, help="USB serial port, e.g. COM7")
    parser.add_argument("--name", help="Initial hostname (only if NVS has no saved name)")
    args = parser.parse_args()
    try:
        config = usb_config(args.profile, args.name)
    except ValueError as exc:
        parser.error(str(exc))
    config["env:" + args.profile]["upload_port"] = args.port
    pio = shutil.which("pio")
    command = [pio] if pio else [sys.executable, "-m", "platformio"]
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", suffix=".ini",
                                     prefix=".bk370_usb_", dir=ROOT, delete=False) as file:
        path = Path(file.name)
        config.write(file)
    try:
        return subprocess.call(command + ["run", "-c", str(path), "-e", args.profile,
                                         "-t", "upload", "--upload-port", args.port], cwd=ROOT)
    finally:
        path.unlink(missing_ok=True)


if __name__ == "__main__":
    raise SystemExit(main())
