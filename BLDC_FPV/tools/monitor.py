"""Read-only ESC Bench telemetry to CSV; no control commands."""
import argparse
import csv
import json
import time
from urllib.request import urlopen

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--host", default="192.168.4.1")
parser.add_argument("--output", default="esc-bench.csv")
args = parser.parse_args()
with open(args.output, "w", newline="", encoding="utf-8") as file:
    writer = csv.writer(file)
    writer.writerow(["ms", "V", "A", "W", "M3_RIGHT", "M4_LEFT"])
    last_ms = None
    try:
        while True:
            try:
                with urlopen(f"http://{args.host}/api/state", timeout=1) as response:
                    state = json.load(response)
                if state["ms"] != last_ms:
                    last_ms = state["ms"]
                    writer.writerow([state["ms"], state["v"], state["a"],
                                     state["w"], *state["actual"][2:4]])
                    file.flush()
                    print(state["ms"], state["v"], state["a"], state["w"])
            except (OSError, ValueError, KeyError) as error:
                print(f"Telemetry unavailable: {error}")
            time.sleep(0.2)
    except KeyboardInterrupt:
        pass
