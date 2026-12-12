#!/usr/bin/env python3
"""Compare two normal-exit Peel GLES logs. Supply the no-dedup run first."""
import argparse
import re
from pathlib import Path


def read_log(path):
    lines = [line for line in path.read_text(errors="replace").splitlines()
             if "peel-gl mode=" in line]
    if len(lines) != 1:
        raise SystemExit(f"{path} needs one normal-exit shader summary")
    values = {k: int(v) for k, v in re.findall(r"(\w+)=(\d+)", lines[0])}
    if values.get("mode") != 2 or values.get("skipped_draws") != 0:
        raise SystemExit(f"{path} must use wait mode without skipped draws")
    if not values.get("waits", 0):
        raise SystemExit(f"{path} has no recorded waits. Check the cache and test route")
    return values


parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("baseline", type=Path)
parser.add_argument("candidate", type=Path)
args = parser.parse_args()
a, b = read_log(args.baseline), read_log(args.candidate)
if (a["reach"], b["reach"]) != (0, 1) or a["w"] != b["w"]:
    parser.error("Use reach 0 then 1 and keep W depth unchanged")
print("metric                 off           on        delta")
for key in ["vs_keys", "vs_sources", "waits", "blocked_us", "max_us", "over16ms", "skipped_draws"]:
    print(f"{key:<14} {a[key]:12} {b[key]:12} {b[key]-a[key]:+12}")
print("Confirm equivalent cold caches, game, scene and duration before interpreting differences.")
