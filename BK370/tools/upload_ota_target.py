"""Upload a selected PlatformIO profile to a named ESP32 or IPv4 address."""
import argparse
import configparser
import ipaddress
from pathlib import Path
import re
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]

def target_address(value):
    value = value.strip().lower()
    try:
        return str(ipaddress.IPv4Address(value))
    except ValueError:
        pass
    host = value.removesuffix('.local')
    if not re.fullmatch(r'[a-z0-9](?:[a-z0-9-]{0,61}[a-z0-9])?', host):
        raise ValueError('Enter an ESP32 hostname or IPv4 address, not a URL.')
    return host + '.local'

def pio_command():
    pio = shutil.which('pio') or shutil.which('platformio')
    if pio:
        return [pio]
    for path in (Path.home()/'.platformio/penv/Scripts/platformio.exe',
                 Path.home()/'.platformio/penv/bin/platformio'):
        if path.is_file():
            return [str(path)]
    return [sys.executable, '-m', 'platformio']

def main():
    cfg = configparser.ConfigParser(interpolation=None)
    cfg.read(ROOT/'platformio.ini', encoding='utf-8')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('profile', choices=[s[4:] for s in cfg.sections() if s.startswith('env:')])
    parser.add_argument('target', help='Hostname, .local address or IPv4 address')
    args = parser.parse_args()
    try:
        address = target_address(args.target)
    except ValueError as exc:
        parser.error(str(exc))
    print(f'OTA: {args.profile} -> {address}', flush=True)
    return subprocess.call(pio_command()+['run','-e',args.profile,'-t','upload','--upload-port',address],cwd=ROOT)

if __name__ == '__main__':
    raise SystemExit(main())
