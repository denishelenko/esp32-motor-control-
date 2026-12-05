"""Check profile pairs, OTA wiring and recovery configuration without hardware."""
import configparser
from pathlib import Path
import runpy
import sys
import tempfile
import types
from unittest.mock import patch

root = Path(__file__).resolve().parents[1]
ini = configparser.ConfigParser(interpolation=None)
ini.read(root / 'platformio.ini', encoding='utf-8')
roles = {
    'single': '-DBK_ROLE=0',
    'main': '-DBK_ROLE=1',
    'main_no_ina226': '-DBK_ROLE=1 -DBK_NO_INA226',
    'remote': '-DBK_ROLE=2',
    'remote_no_ina226': '-DBK_ROLE=2 -DBK_NO_INA226',
    'motor_calibration': '-DBK_MOTOR_CALIBRATION',
    'main_shared': '-DBK_ROLE=1 -DBK_SHARED_CABLE',
    'main_shared_no_ina226': '-DBK_ROLE=1 -DBK_SHARED_CABLE -DBK_NO_INA226',
    'remote_shared': '-DBK_ROLE=2 -DBK_SHARED_CABLE',
    'remote_shared_no_ina226': '-DBK_ROLE=2 -DBK_SHARED_CABLE -DBK_NO_INA226',
}
profiles = {name for base in roles for name in (base, base + '_ota')}
swapped = {'main_swapped_ota', 'remote_swapped_ota'}
assert {s[4:] for s in ini.sections() if s.startswith('env:')} == profiles | swapped
for role, target in [('main', 'remote'), ('remote', 'main')]:
    section = ini[f'env:{role}_swapped_ota']
    assert section['extends'] == f'env:{role}_ota'
    assert section['build_flags'] == '${env:' + role + '_ota.build_flags} -DBK370_SWAP_ROLES'
    assert section['upload_port'] == '${ota_targets.' + target + '}'
assert ini['env']['upload_protocol'] == 'espota'
assert ini['env']['upload_flags'] == '--port=3232'
assert ini['env']['extra_scripts'] == 'pre:ota_upload.py'
assert ini['env']['board_build.partitions'] == 'default_16MB.csv'
assert ini['platformio']['default_envs'] == 'main'
for name, flags in roles.items():
    local = ini['env:' + name]
    ota = ini['env:' + name + '_ota']
    remote = name.startswith('remote')
    assert local['build_flags'] == '${env.build_flags} ' + flags
    assert local['upload_port'] == ('192.168.5.1' if remote else '192.168.4.1')
    assert ota['extends'] == 'env:' + name
    assert ota['build_flags'] == '${env:' + name + '.build_flags} -DBK_HOME_WIFI'
    assert ota['upload_port'] == ('${ota_targets.remote}' if remote else '${ota_targets.main}')
for sketch in (root / 'Arduino IDE').glob('*/*.ino'):
    source = sketch.read_text(encoding='utf-8')
    assert source.startswith('#include <MainOtaSettings.h>')
    assert '#define BK370_OTA_PASSWORD' not in source
assert len(list((root / 'Arduino IDE').glob('*/*.ino'))) == 6
calibration = (root / 'src/MotorCalibration.h').read_text(encoding='utf-8')
assert 'startOta(WiFi.softAPIP());' in calibration
assert 'if (otaReady_) ArduinoOTA.handle();' in calibration
assert 'if (homeWifi_) serviceHomeWifi();' in calibration
carriage = (root / 'src/BK370Carriage.h').read_text(encoding='utf-8')
assert 'WiFi.mode(HomeWifi ? WIFI_STA : WIFI_AP_STA);' in carriage
assert 'WiFi.softAP(RemoteSSID, Password, Channel)' in carriage
assert 'const IPAddress ip(192, 168, 5, 1);' in carriage
assert 'if constexpr (!HomeWifi && Role != 1) return;' not in carriage
assert 'p.ifidx = WIFI_IF_STA;' in carriage
assert 'p.channel = HomeWifi ? 0 : Channel;' in carriage
assert 'stopBoth(now, "OTA update");' in carriage
assert 'local_.stop(now, "OTA update");' in carriage
assert 'if (active()) finish(Phase::Failed, "OTA update");' in calibration

class FakeEnv(dict):
    def subst(self, key):
        assert key == '$PROJECT_DIR'
        return self['project']
    def GetProjectOption(self, key):
        assert key == 'upload_protocol'
        return self['protocol']
    def Append(self, **kw):
        self.update(kw)

script = types.ModuleType('SCons.Script')
scons = types.ModuleType('SCons')
scons.Script = script
with tempfile.TemporaryDirectory() as tmp, patch.dict(sys.modules, {'SCons': scons, 'SCons.Script': script}):
    tmp = Path(tmp)
    (tmp / 'BK370').mkdir()
    header = tmp / 'secrets.local.h'
    def run(protocol='espota', targets=('upload',)):
        script.COMMAND_LINE_TARGETS = list(targets)
        env = FakeEnv(project=str(tmp / 'BK370'), protocol=protocol)
        runpy.run_path(str(root / 'ota_upload.py'), init_globals={'Import': lambda _: None, 'env': env})
        return env
    header.write_text('#define MC_OTA_PASSWORD "TestPassword_123"\n')
    assert run()['UPLOAD_FLAGS'] == ['--auth=TestPassword_123']
    gan = root.parent / '12GAN20-20/PlatformIO/ota_upload.py'
    if gan.is_file():
        gan_env = FakeEnv(project=str(tmp / '12GAN20-20/PlatformIO'), protocol='espota')
        runpy.run_path(str(gan), init_globals={'Import': lambda _: None, 'env': gan_env})
        assert gan_env['UPLOAD_FLAGS'] == ['--auth=TestPassword_123']
    else:
        print('SKIP GAN uploader: sibling project not in BK370 archive')
    assert 'UPLOAD_FLAGS' not in run('esptool')
    header.write_text('#define MC_OTA_PASSWORD ""\n')
    assert 'UPLOAD_FLAGS' not in run(targets=())
    assert 'UPLOAD_FLAGS' not in run('esptool')
    try:
        run()
    except RuntimeError as err:
        assert 'MC_OTA_PASSWORD' in str(err)
    else:
        raise AssertionError('Blank OTA password accepted')

usb = runpy.run_path(str(root / 'usb_upload.py'))['usb_config']
original = (root / 'platformio.ini').read_bytes()
for profile in profiles | swapped:
    config = usb(profile)
    assert config['env']['upload_protocol'] == 'esptool'
    assert config['env:' + profile]['upload_protocol'] == 'esptool'
    assert 'upload_flags' not in config['env']
    assert 'extra_scripts' not in config['env']
    assert config['env:' + profile]['build_flags'] == ini['env:' + profile]['build_flags']
    if profile.endswith('_ota'):
        assert config['env:' + profile]['extends'] == ini['env:' + profile]['extends']
assert (root / 'platformio.ini').read_bytes() == original
try:
    usb('invalid_profile')
except ValueError:
    pass
else:
    raise AssertionError('Invalid profile accepted')
print('PASS: 22 profiles, reversed roles, OTA paths, shared password, USB configuration')
