#!/usr/bin/env bash
set -eu
here=$(cd "$(dirname "$0")" && pwd)
out=$(realpath -m "${1:-build-vga740}")
mkdir -p "$out"
bw=$(mktemp -d "$out/bw-XXXXXX")
git -C "$bw" init -q
git -C "$bw" fetch --depth=1 https://github.com/royedmund/Atari-XE-XEGS-BW-DOS.git 962f00c379482212705e84190de32d2fa8bd76a5
git -C "$bw" checkout -q --detach FETCH_HEAD
git -C "$bw" apply PICO/experimental/VGA/firmware.patch
grep -q 'PICO 2 W 0.7.40' "$bw/PICO/firmware/wifi/vga.c"
cc -std=c11 -I"$bw/PICO/firmware/wifi" "$here/test.c" -o "$out/check"
"$out/check"
cmake -G Ninja -S "$here" -B "$out" -DBW_ROOT="$bw" -DCMAKE_BUILD_TYPE=Release
cmake --build "$out" --target VGA740 --parallel 4
