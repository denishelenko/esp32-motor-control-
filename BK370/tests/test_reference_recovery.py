"""Host-side test of production Motion.h, using fake hardware. Requires Python, g++ and Node.js."""
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    temp = Path(tmp)
    source = (root / "src/Motion.h").read_text(encoding="utf-8")
    assert source.count('#include "BatteryMonitor.h"') == 1
    (temp / "Motion_host.h").write_text(source.replace('#include "BatteryMonitor.h"', '#include "reference_host_stubs.h"'), encoding="utf-8")
    exe = temp / "reference_test"
    subprocess.run(["g++", "-std=c++17", "-Wall", "-Wextra", "-I", str(temp), "-I", str(root / "src"), "-I", str(root / "tests"), str(root / "tests/reference_recovery.cpp"), "-o", str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
    web = (root / "src/WebUi.h").read_text(encoding="utf-8")
    script = web.split("<script>", 1)[1].split("</script>", 1)[0]
    for key in ("__SINGLE__", "__SHARED__", "__MIXED_GAN__"):
        script = script.replace(key, "false")
    (temp / "web.js").write_text(script, encoding="utf-8")
    subprocess.run(["node", "--check", str(temp / "web.js")], check=True)
    print("PASS embedded web JavaScript syntax")
