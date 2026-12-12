#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-or-later
# Run the real options parser against an isolated directory and a fake frontend.
set -euo pipefail
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
mkdir -p "$tmp/runtime" "$tmp/data/banana" "$tmp/data/peel"
cp standalone/runtime/core-options.cfg "$tmp/runtime/"
sed "s|/data/|$tmp/data/|g; s|/run/peel-options|$tmp/peel-options|g" standalone/run-peel > "$tmp/run-peel"
cd "$tmp"
unset BANANA_DATA MESA_SHADER_CACHE_MAX_SIZE
touch runtime/azahar_libretro.so test.3ds data/banana/settings.conf data/peel/settings.conf
cat >runtime/peel <<'EOF'
#!/bin/sh
grep '^citra_shaders_accurate_mul ' "$PEEL_OPTS"
printf 'cache=%s\n' "$MESA_SHADER_CACHE_MAX_SIZE"
EOF
chmod +x runtime/peel
export PEEL_GAME_SETTINGS="$tmp/profile"
check() {
    local actual
    actual=$(sh ./run-peel "$tmp/test.3ds")
    test "$actual" = "citra_shaders_accurate_mul = \"$1\"
cache=${2:-2G}" || {
        echo "Expected $1, got $actual"; exit 1;
    }
}
check disabled
echo 'peel_accurate_mul = on' > data/peel/settings.conf
check enabled
echo 'peel_accurate_mul = off' > profile
check disabled
echo 'peel_accurate_mul = off' > data/peel/settings.conf
echo 'peel_accurate_mul = on' > profile
check enabled
echo 'test.3ds = off' > data/banana/peel-per-game-accmul.conf
check disabled
echo 'peel_shader_cache = 1G' >>data/peel/settings.conf
check disabled 1G
echo 'peel_shader_cache = 512M' >>profile
check disabled 512M
echo 'PASS default 2G, global 1G, game 512M'
echo 'PASS accurate multiplication defaults off, global on, game off/on and legacy per-game override'
