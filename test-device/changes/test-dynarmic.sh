#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Test the vendored A32 translator with the same libraries used to link the core.
set -euo pipefail
qemu=${QEMU:-qemu-aarch64-static}
export QEMU_LD_PREFIX=${QEMU_LD_PREFIX:-/usr/aarch64-linux-gnu}
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
aarch64-linux-gnu-g++ -std=gnu++20 -DNDEBUG -O2 \
    -Icore/externals/boost \
    -Icore/externals/fmt/include \
    -Icore/externals/dynarmic/externals/mcl/include \
    -Icore/externals/dynarmic/src \
    -Icore/externals/dynarmic/tests \
    -Icore/externals/oaknut/include \
    -Icore/externals/dynarmic/externals/robin-map/include \
    core/tools/jitfuzz/jitfuzz.cpp core/externals/dynarmic/tests/fuzz_util.cpp \
    build/externals/dynarmic/src/dynarmic/libdynarmic.a \
    build/externals/dynarmic/externals/mcl/src/libmcl.a \
    build/externals/fmt/libfmt.a -o "$tmp/jitcheck"
# The two masks differ by 0x20000 (translate_directly). fm enables the host MMU.
timeout 120 "$qemu" "$tmp/jitcheck" pt 200 1212 40944 172016 24 slice=7
timeout 120 "$qemu" "$tmp/jitcheck" fm 256 20261212 40944 172016 24 slice=7 | tee "$tmp/fm.log"
grep -q 'translated directly' "$tmp/fm.log"
timeout 180 "$qemu" "$tmp/jitcheck" fm 1000 2121 40944 172016 32 slice=1
