#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
: "${ZIG:=zig}"
export ZIG_GLOBAL_CACHE_DIR="$PWD/.cache/zig/global"
export ZIG_LOCAL_CACHE_DIR="$PWD/.cache/zig/local"
mkdir -p build/arm64
"$ZIG" cc -target aarch64-linux-musl -static -Os -Wall -Wextra -Werror -D__user= -Isrc/include src/gui.c -o build/arm64/gui
"$ZIG" cc -target aarch64-linux-musl -static -Os -Wall -Wextra -Werror src/init_usb.c -o build/arm64/init
for pair in 'platform_mount:platform-mount' 'driver_loader:driver-loader' 'set_value:set-value' 'suspend_probe:suspend-probe' 'web_reader:web-reader' 'aios_runtime:aios-run';do
 source=${pair%:*};output=${pair#*:}
 "$ZIG" cc -target aarch64-linux-musl -static -Os -Wall -Wextra -Werror "src/$source.c" -o "build/arm64/$output"
done
printf 'ARM64 core compiled. No phone was accessed.\n'
