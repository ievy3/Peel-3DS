#!/bin/bash
set -euo pipefail
mkdir -p build/zest
for path in zest/light/*.comp; do
    name=${path##*/}
    python3 -c 'import json,pathlib,sys; print(json.dumps(pathlib.Path(sys.argv[1]).read_text()))' "$path" > "build/zest/${name%.comp}.inc"
done
aarch64-linux-gnu-gcc -O2 -mcpu=cortex-a55 -o build/peel front/peel.c zest/light/framegen.c \
    -Izest -Ibuild/zest -Icore/externals/libretro-common/libretro-common/include \
    -isystem "$1/include" -isystem "$2" -isystem "$2/libdrm" -isystem "$2/freetype2" \
    -L/usr/lib/aarch64-linux-gnu -L"$3" -Wl,--allow-shlib-undefined -l:libGLESv2.so.2 -ldrm -lasound -ldl -lm -lpthread
aarch64-linux-gnu-strip build/peel
