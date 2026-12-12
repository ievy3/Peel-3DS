#!/usr/bin/env bash
# Rebuild the standalone app from the published source archive.
set -euo pipefail
base=$(realpath "${1:?v0.1.0 installation ZIP}")
src=$(realpath "${2:?extracted v0.1.1 source directory}")
mesa=$(realpath "${3:?Mesa source directory with include/}")
output=$(realpath -m "${4:?new ZIP path}")
here=$(cd "$(dirname "$0")" && pwd)
cd "$src"
python3 r22/build.py -j "${JOBS:-6}"
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
printf '%s  %s\n' 67aed5d08e4b8726b73de32de7618e2a9dad2c15bf5ceb9636e08f3253967b5e "$base" | sha256sum --check -
unzip -q "$base" 'store/apps/peel3ds/runtime/mesa/*' -d "$tmp"
bash r22/build-front.sh "$mesa" "${TARGET_INCLUDE:-/usr/include}" "$tmp/store/apps/peel3ds/runtime/mesa"
bash r22/build-library.sh banana build/library
sh -n standalone/run-peel
bash r22/test-launcher.sh
python3 "$here/package.py" "$base" "$src" "$output"
