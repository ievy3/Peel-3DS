#!/bin/bash
set -euo pipefail
banana=$1
here=standalone
export PKG_CONFIG_LIBDIR=/usr/lib/aarch64-linux-gnu/pkgconfig
read -ra flags <<<"$(pkg-config --cflags --libs freetype2 libdrm libpng)"
aarch64-linux-gnu-g++ -std=c++17 -Os -s -Wall -Wextra -I"$banana/ui" \
  "$here/library.cpp" "$here/vendor/rom3ds_icon.cpp" "$banana"/ui/src/{kms,colors,input}.cpp "$banana/ui/rnds/RndsRaster.cpp" \
  "${flags[@]}" -l:libzstd.a -lasound -pthread -o "$2"
sha256sum "$2"
