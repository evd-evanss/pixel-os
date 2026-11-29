#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
: "${ZIG:=zig}"
export ZIG_GLOBAL_CACHE_DIR="$PWD/.cache/zig/global"
export ZIG_LOCAL_CACHE_DIR="$PWD/.cache/zig/local"
deps="${PIXEL_DEPS_ROOT:-$PWD/local/alpine-root}"
[ -f "$deps/usr/lib/libcrypto.so.3" ] || { printf 'Run make fetch-runtime first.\n' >&2;exit 1; }
mkdir -p build/arm64
"$ZIG" cc -target aarch64-linux-musl -Os -Wall -Wextra -Werror -I"$deps/usr/include/freetype2" src/font_raster.c "$deps/usr/lib/libfreetype.so.6" -Wl,-dynamic-linker,/lib/ld-musl-aarch64.so.1 -o build/arm64/font-raster
"$ZIG" cc -target aarch64-linux-musl -Os -Wall -Wextra -Werror -I"$deps/usr/include" src/browser_bridge.c "$deps/usr/lib/libX11.so.6" "$deps/usr/lib/libXtst.so.6" -Wl,-dynamic-linker,/lib/ld-musl-aarch64.so.1 -o build/arm64/browser-bridge
for pair in 'wifi_psk:wifi-psk' 'update_helper:update-helper';do
 source=${pair%:*};output=${pair#*:}
 "$ZIG" cc -target aarch64-linux-musl -Os -Wall -Wextra -Werror "src/$source.c" "$deps/usr/lib/libcrypto.so.3" -Wl,-dynamic-linker,/lib/ld-musl-aarch64.so.1 -o "build/arm64/$output"
done
