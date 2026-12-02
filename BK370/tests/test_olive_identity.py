"""Check device selection and visual layout using offline fixtures."""
from pathlib import Path
import runpy, json, re, subprocess, tempfile
ROOT=Path(__file__).resolve().parents[1]
sel=runpy.run_path(str(ROOT/'tools/upload_ota_target.py'))
for src,dst in [('carriage-02','carriage-02.local'),('CARRIAGE-02.local','carriage-02.local'),('192.168.88.131','192.168.88.131')]:
    assert sel['target_address'](src)==dst
for bad in ['http://carriage-02.local','a b','-bad','', 'bad.local.local']:
    try: sel['target_address'](bad)
    except ValueError: pass
    else: raise AssertionError(bad)
usb=runpy.run_path(str(ROOT/'usb_upload.py'))['usb_config']
assert usb('main_ota','carriage-02')['env:main_ota']['build_flags'].endswith('-DBK370_DEVICE_NAME_TOKEN=carriage-02')
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'name.cpp';p.write_text('#include "MainOtaSettings.h"\nconst char *name = BK370_DEVICE_NAME;\n')
    pre=subprocess.check_output(['g++','-E','-P','-I'+str(ROOT/'src'),'-DBK370_DEVICE_NAME_TOKEN=carriage-02',str(p)],text=True)
    assert '"carriage-02"' in pre,pre
for n in ['BK370Carriage','MotorCalibration']:
    s=(ROOT/'src'/f'{n}.h').read_text();assert 'loadDeviceName(' in s and 'ArduinoOTA.setHostname(deviceName_.c_str())' in s and 'MDNS.begin(' in s
s=(ROOT/'src/WebUi.h').read_text();assert s.index('<summary>Ручне калібрування</summary>')<s.index('id="left"')<s.index('id="rampSettings"')
assert 'background:#4D7C0F' in s and 'batteryIcon i{display:none}' in s
if (ROOT/'.vscode/tasks.json').is_file():
    j=json.loads((ROOT/'.vscode/tasks.json').read_text());assert len(j['inputs'][0]['options'])==20
else:
    print('SKIP VS Code task: absent from input archive')
print('PASS: OTA targets, provisioning token, manual layout, battery badge')
