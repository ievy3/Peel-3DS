#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Run from a directory containing core/, build/ and changes/ after the r22 build.
set -euo pipefail
qemu=${QEMU:-qemu-aarch64-static}
export QEMU_LD_PREFIX=${QEMU_LD_PREFIX:-/usr/aarch64-linux-gnu}
so=$PWD/build/bin/Release
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
aarch64-linux-gnu-g++ -std=gnu++20 -DNDEBUG -DHAVE_LIBRETRO -DENABLE_OPENGL -DENABLE_SOFTWARE_RENDERER -DBOOST_ALL_NO_LIB -DFMT_HEADER_ONLY -Wno-psabi \
    -Icore/src \
    -Ibuild/src \
    -Icore/externals/boost \
    -Icore/externals/fmt/include \
    -Icore/externals/nihstro/include \
    -Icore/externals/oaknut/include \
    -Icore/externals/libretro-common/libretro-common/include \
    -Icore/externals/xxHash \
    -Icore/externals/dynarmic/externals/robin-map/include -O1 -c changes/regression.cpp -o "$tmp/regression.o"
aarch64-linux-gnu-g++ "$tmp/regression.o" -L"$so" -l:azahar_libretro.so -o "$tmp/regression"
timeout 120 "$qemu" -E LD_LIBRARY_PATH="$so" "$tmp/regression"
if [ "$#" -eq 0 ]; then exit 0; fi
if [ "$#" -ne 2 ]; then echo 'Expected r20 shared object and test .3dsx' >&2; exit 2; fi
probe=$(realpath "$2")
aarch64-linux-gnu-gcc -O2 -Icore/externals/libretro-common/libretro-common/include \
    changes/probe.c -L"$so" -l:azahar_libretro.so -o "$tmp/probe"
for ver in r20 r22; do
    mkdir "$tmp/$ver"
    if [ "$ver" = r20 ]; then lib="$1"; else lib="$so/azahar_libretro.so"; fi
    ln -s "$(realpath "$lib")" "$tmp/$ver/azahar_libretro.so"
    HOME="$tmp/$ver" timeout 120 "$qemu" -E LD_LIBRARY_PATH="$tmp/$ver" \
        "$tmp/probe" "$probe" > "$tmp/$ver.log"
    grep '^step ' "$tmp/$ver.log" > "$tmp/$ver.hash"
    test "$(wc -l < "$tmp/$ver.hash")" -eq 3
    echo "$ver"
    cat "$tmp/$ver.hash"
done
diff -u "$tmp/r20.hash" "$tmp/r22.hash"
echo "PASS r20 and r22 frame counts and pixels match at steps 40, 56 and 72"
