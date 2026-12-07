"""Upload by the current network address and persist a new hostname."""
import argparse
import configparser
from pathlib import Path
import re
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent


def ota_config(profile, host, name):
    config = configparser.ConfigParser(interpolation=None)
    config.read(ROOT / "platformio.ini", encoding="utf-8")
    section = "env:" + profile
    if section not in config:
        raise ValueError(f"Unknown profile: {profile}")
    if not re.fullmatch(r"[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?", name):
        raise ValueError("Invalid device name: lowercase letters, digits and hyphens")
    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9.-]{0,252}", host):
        raise ValueError("Use the current hostname or IPv4 address")
    config[section]["upload_protocol"] = "espota"
    config[section]["upload_port"] = host
    config[section]["build_flags"] += " -DBK370_DEVICE_NAME_TOKEN=" + name
    return config


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", help="Target firmware environment")
    parser.add_argument("--port", required=True, help="Current hostname or IP")
    parser.add_argument("--name", required=True, help="New hostname, without .local")
    args = parser.parse_args()
    try:
        config = ota_config(args.profile, args.port, args.name)
    except ValueError as exc:
        parser.error(str(exc))
    pio = shutil.which("pio")
    command = [pio] if pio else [sys.executable, "-m", "platformio"]
    with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8", suffix=".ini",
                                     prefix=".bk370_ota_", dir=ROOT, delete=False) as file:
        path = Path(file.name)
        config.write(file)
    try:
        return subprocess.call(command + ["run", "-c", str(path), "-e", args.profile,
                                         "-t", "upload", "--upload-port", args.port], cwd=ROOT)
    finally:
        path.unlink(missing_ok=True)


if __name__ == "__main__":
    raise SystemExit(main())
