#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 tools/generate.py "$tmp/catalog.h"
cc -I"$tmp" -std=c11 -Wall -Wextra -Werror -fsanitize=undefined tests/check.c -o "$tmp/check"
"$tmp/check"
cc -std=c11 -Wall -Wextra -Werror -fsanitize=undefined tests/display.c -o "$tmp/display"
"$tmp/display"
echo 'PASS: VGA ownership and native display handover'
cc -I"$tmp" -std=c11 -Wall -Werror -Wno-unused-function -fsanitize=undefined tests/gm.c -o "$tmp/gm"
(cd "$tmp" && ./gm)
cc -std=c11 -Wall -Wextra -Werror -fsanitize=undefined tests/serial.c -o "$tmp/serial"
"$tmp/serial"
cc -std=c11 -Wall -Wextra -Werror -Itests -Isdk -fsanitize=undefined tests/studio.c -o "$tmp/studio"
"$tmp/studio"
cc -std=c11 -Wall -Wextra -Werror -Isdk -fsanitize=undefined tests/gui.c -o "$tmp/gui"
"$tmp/gui"
cc -std=c11 -Wall -Wextra -Werror -pthread -Itests -Isdk -fsanitize=undefined tests/dual_core.c -o "$tmp/dual"
timeout 20 "$tmp/dual"
cc -std=c11 -Wall -Wextra -Werror -Itests -Isdk -fsanitize=undefined tests/beat_rd6.c -o "$tmp/beat"
"$tmp/beat"
cc -std=c11 -Wall -Wextra -Werror -Itests -Isdk -fsanitize=undefined tests/desktop.c -o "$tmp/desktop"
"$tmp/desktop"
cc -std=c11 -Wall -Wextra -Werror -Itests -Isdk -fsanitize=undefined tests/miditrack.c -o "$tmp/miditrack"
"$tmp/miditrack"
cc -std=c11 -Wall -Wextra -Werror -Itests -Isdk -fsanitize=undefined tests/fb01.c -o "$tmp/fb01"
"$tmp/fb01"
cc -std=c11 -Wall -Wextra -Werror -Itests -Isdk -fsanitize=undefined tests/sc55.c -o "$tmp/sc55"
"$tmp/sc55"
