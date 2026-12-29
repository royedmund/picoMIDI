#!/usr/bin/env bash
set -euo pipefail
export DIN_HOME=$(cd "$(dirname "$0")" && pwd)
export XEGS_BUILD_ROOT=${XEGS_BUILD_ROOT:-/mnt/d/Downloads/picoMIDI-builds}
mkdir -p "$XEGS_BUILD_ROOT"
work=$(mktemp -d "$XEGS_BUILD_ROOT/source-XXXXXX")
git -C "$work" init -q
git -C "$work" remote add origin https://github.com/royedmund/Atari-XE-XEGS-BW-DOS.git
git -C "$work" fetch --depth=1 origin 3823e6216a59716bbddf589b93293d6daec8c1fd
git -C "$work" checkout -q --detach FETCH_HEAD
cd "$work"
python3 "$DIN_HOME/tools/overlay.py" prepare
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/native_sdk.py"
"$HOME/xegs-venv/bin/python3" PICO/tests/test_picoupd.py
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/reasons.py"
bash Build-XEGS.sh --image | tee "$work/image.log"
export_image=$(sed -n "s/^PASS image verified release //p" "$work/image.log")
"${HOME}/xegs-venv/bin/python3" "$DIN_HOME/tests/atari.py" "$export_image"
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tools/edition.py" "$export_image"
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/studio.py" "$export_image"
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/atari.py" "$export_image"
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/test_gui_clients.py" "$export_image"
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/desk_load.py" "$export_image"
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/tracker.py" "$export_image"
"$HOME/xegs-venv/bin/python3" "$DIN_HOME/tests/app_sdk.py" "$export_image"
# Discard duplicate staging executables after comparison. Only the verified
# D2 kit and image carry application binaries in the published release.
test -s "$export_image/picoMIDI-D2.zip"
find "$export_image" -maxdepth 1 -type f -name '*.COM' -delete
(cd "$export_image" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum >SHA256SUMS && sha256sum --check --quiet SHA256SUMS)
bash Build-XEGS.sh --firmware
