"""Run actual motion/feedback logic with simulated GPIO/encoder and check embedded scripts."""
from pathlib import Path
import subprocess
import tempfile
root = Path(__file__).resolve().parents[1]
with tempfile.TemporaryDirectory() as tmp:
    temp = Path(tmp)
    source = (root / 'src/Motion.h').read_text(encoding='utf-8')
    (temp / 'Motion_host.h').write_text(source.replace('#include "BatteryMonitor.h"', '#include "reference_host_stubs.h"'), encoding='utf-8')
    adaptive = temp / 'adaptive_travel'
    subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-I', str(root / 'src'), str(root / 'tests/adaptive_travel.cpp'), '-o', str(adaptive)], check=True)
    subprocess.run([str(adaptive)], check=True)
    exe = temp / 'motion_sync'
    subprocess.run(['g++', '-std=c++17', '-Wall', '-Wextra', '-Werror', '-I', str(temp), '-I', str(root / 'src'), '-I', str(root / 'tests'), str(root / 'tests/motion_sync.cpp'), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
    for name in ('WebUi', 'MotorCalibration', 'LogPage'):
        text = (root / f'src/{name}.h').read_text(encoding='utf-8')
        js = text.split('<script>', 1)[1].split('</script>', 1)[0]
        for key in ('__SINGLE__', '__SHARED__', '__MIXED_GAN__'):
            js = js.replace(key, 'false')
        path = temp / f'{name}.js'
        path.write_text(js, encoding='utf-8')
        subprocess.run(['node', '--check', str(path)], check=True)
    print('PASS all 3 embedded JavaScript syntax checks')
