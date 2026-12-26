#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
python3 tools/generate.py "$tmp/catalog.h"
cc -I"$tmp" -std=c11 -Wall -Wextra -Werror -fsanitize=undefined tests/check.c -o "$tmp/check"
"$tmp/check"
