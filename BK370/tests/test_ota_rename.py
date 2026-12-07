"""Check OTA rename configuration without uploading firmware."""
from pathlib import Path
import runpy

root = Path(__file__).resolve().parents[1]
config = runpy.run_path(str(root / "ota_rename.py"))["ota_config"]
original = (root / "platformio.ini").read_bytes()
result = config("remote_ota", "carriage-01.local", "carriage-02")
assert result["env:remote_ota"]["upload_port"] == "carriage-01.local"
assert result["env:remote_ota"]["upload_protocol"] == "espota"
assert result["env:remote_ota"]["build_flags"].endswith("-DBK370_DEVICE_NAME_TOKEN=carriage-02")
assert result["env"]["extra_scripts"] == "pre:ota_upload.py"
assert result["env"]["upload_flags"] == "--port=3232"
for args in (("bad_profile","host.local","name"),("remote_ota","host.local","bad.local"),("remote_ota","--bad","name")):
    try:
        config(*args)
    except ValueError:
        pass
    else:
        raise AssertionError("Invalid argument accepted")
assert (root / "platformio.ini").read_bytes() == original
print("PASS: OTA rename preserves auth and permanent configuration")
