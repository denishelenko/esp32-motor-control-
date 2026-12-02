"""Passive HTTP range test for BK370; Python 3, no dependencies."""
import argparse
import csv
import datetime as dt
import json
import statistics
import time
import urllib.request
from pathlib import Path

FIELDS = ['timestamp', 'distance_m', 'sample', 'ok', 'rtt_ms', 'error', 'boot', 'uptime_ms', 'mode', 'rssi_dbm', 'channel', 'ip', 'wifi_disconnects', 'got_ip', 'last_wifi_reason', 'ws_opened', 'ws_closed', 'ws_clients', 'operator_timeouts', 'max_loop_gap_ms', 'max_broadcast_gap_ms', 'free_heap']

def probe(url, timeout):
    start = time.monotonic()
    try:
        req = urllib.request.Request(url, headers={'Cache-Control': 'no-cache', 'Connection': 'close'})
        with urllib.request.urlopen(req, timeout=timeout) as response:
            data = json.load(response)
        if 'boot' not in data or 'uptime_ms' not in data:
            raise ValueError('Not a BK370 network/status response')
        return {'ok': 1, 'rtt_ms': round((time.monotonic()-start)*1000, 1), **{k: data[k] for k in FIELDS[6:] if k in data}}
    except (OSError, ValueError) as exc:
        return {'ok': 0, 'rtt_ms': round((time.monotonic()-start)*1000, 1), 'error': str(exc)}

def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--host', default='motor-control.local', help='ESP IP or hostname (IP recommended)')
    p.add_argument('--distance', type=float, required=True, help='Measured distance in metres')
    p.add_argument('--seconds', type=float, default=60)
    p.add_argument('--interval', type=float, default=0.5)
    p.add_argument('--timeout', type=float, default=1.5)
    p.add_argument('--out', default='wifi_range.csv')
    a = p.parse_args()
    if a.distance < 0 or a.seconds <= 0 or a.interval < .25 or a.timeout <= 0:
        p.error('Positive duration/timeout, distance >=0, interval >=0.25 s required')
    url = 'http://' + a.host.rstrip('/') + '/network/status'
    path = Path(a.out)
    exists = path.exists() and path.stat().st_size > 0
    rows = []
    print('Passive test. Secure the stationary carriage; no motor commands are sent.')
    with path.open('a', encoding='utf-8', newline='') as f:
        writer = csv.DictWriter(f, fieldnames=FIELDS)
        if not exists: writer.writeheader()
        end = time.monotonic() + a.seconds
        try:
            while time.monotonic() < end:
                start = time.monotonic()
                row = probe(url, a.timeout)
                row.update(timestamp=dt.datetime.now().astimezone().isoformat(timespec='milliseconds'), distance_m=a.distance, sample=len(rows)+1)
                writer.writerow(row); f.flush(); rows.append(row)
                print(f"{row['sample']:4} | {'OK' if row['ok'] else 'FAIL':4} | {row['rtt_ms']:7.1f} ms | RSSI {row.get('rssi_dbm','—')} | {row.get('error','')}")
                time.sleep(max(0, min(a.interval-(time.monotonic()-start), end-time.monotonic())))
        except KeyboardInterrupt:
            pass
    if rows:
        good = [r for r in rows if r['ok']]
        print(f"HTTP success: {len(good)}/{len(rows)}; failed: {(1-len(good)/len(rows))*100:.1f}%")
        if good:
            rtt=sorted(r['rtt_ms'] for r in good); print(f"RTT median={statistics.median(rtt):.1f} ms; max={rtt[-1]:.1f} ms")
            rssi=[r['rssi_dbm'] for r in good if 'rssi_dbm' in r]
            if rssi: print(f"RSSI min={min(rssi)}; median={statistics.median(rssi):.1f} dBm")
            print('Observed boot IDs:', ', '.join(map(str, sorted({r['boot'] for r in good}))))
    print('CSV:', path.resolve())

if __name__ == '__main__':
    main()
