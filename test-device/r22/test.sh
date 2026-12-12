#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Run in the r22 source tree after building the core.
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
    -Icore/externals/dynarmic/externals/robin-map/include -O1 -c r22/test.cpp -o "$tmp/regression.o"
aarch64-linux-gnu-g++ "$tmp/regression.o" -L"$so" -l:azahar_libretro.so -o "$tmp/regression"
for reach in 0 1; do
    mkdir "$tmp/$reach"
    (cd "$tmp/$reach"; PEEL_BOTTOM_SCALE=0.75 AZAHAR_VS_BOOL_SPECIALIZATION=1 PEEL_GL_REACHABLE_VS=$reach PEEL_GL_VERTEX_W=$reach "$qemu" -E LD_LIBRARY_PATH="$so" "$tmp/regression")
done
cp -r "$tmp/0" "$tmp/1" build/
g++ -O2 -std=c++17 -I"$1"/include r22/egl.cpp -o build/egl -l:libEGL.so.1 -l:libGLESv2.so.2
EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 build/egl
PEEL_TEST_ES31=1 EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1 build/egl
aarch64-linux-gnu-gcc -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections -Icore/externals/libretro-common/libretro-common/include -Izest -isystem "$2" -isystem "$2"/libdrm -isystem "$2"/freetype2 r22/ui-test.c -o build/ui-test -lm -ldl
(cd "$tmp"; QEMU_LD_PREFIX=/usr/aarch64-linux-gnu "$qemu" "$OLDPWD/build/ui-test")
