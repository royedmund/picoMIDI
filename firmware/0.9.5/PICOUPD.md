# picoMIDI 0.9.5 — Atari PICOUPD

## Update the existing Windows checkout

Use Windows PowerShell 5.1. Run each line separately and stop on errors. Keep local work committed or backed up before changing branches. If git status lists any changes, stop and save them first.

```powershell
Set-Location -LiteralPath 'D:\Downloads\picoMIDI' -ErrorAction Stop
git status --short
git fetch origin
git switch main
git pull --ff-only origin main
Get-FileHash .\firmware\0.9.5\ATARISIO.UPD -Algorithm SHA256
```

Expected SHA-256 for the published package

```
8e34eba0511343db1e7a527ee8ff88b787065204b49606fd6f683a52bf1c8016
```

## Optional local rebuild

The published firmware is ready to use. To build from the checkout, use the installed WSL toolchain with Git, Node, cc65, Arm GCC, CMake, Ninja and py65 1.2.0 in ~/xegs-venv. The script fetches pinned sources and SDK dependencies online. The top-level CMake test only plays a note.

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Build-PicoMIDI.ps1
Get-ChildItem 'D:\Downloads\picoMIDI-builds\*-firmware-*\release\VGA8\ATARISIO.UPD' | Sort-Object LastWriteTime -Descending | Select-Object -First 1 FullName,Length,LastWriteTime | Format-List
```

Only use a local build after the firmware verification passes. Check the timestamp matches this run. The published checksum applies to the distributed build.

## Install

1. Check the installed version and slot status on VGA. If already at 0.9.5, skip flashing. If the display reports OFF or missing slots, use the matched BOOTSEL firmware instead. A regular UF2 does not provision A/B slots.
2. Power off and back up the SD card. Extract the archive on the PC. Copy only its UPDATE folder to the physical card root. Back up any previous package first. The final path must be UPDATE\ATARISIO.UPD. Keep PICOHD.IMG and your data.
3. The matching utility is already in the 0.9.5 disk image. If needed, import Atari/PICOUPD.COM into D2:>TOOLS using the image manager on a backup copy. After the firmware update, shut down and use the matched 0.9.5 image on a spare card. A firmware update alone leaves all old disk clients in place.
4. Boot BW-DOS and enter D2:>TOOLS>PICOUPD.COM. Confirm that installed is older, candidate is 000.009.005 and preflight succeeds. Press Y only at the install prompt. Keep both devices powered until the Pico restarts and the Atari verifies D1 and cold starts.
5. Confirm v0.9.5 on VGA. If D1 is unconfirmed, R rechecks without writing again. Error 03 means same or older. Error 05 means no safe inactive slot. Exit with ESC on preflight failure. Never force a flash.
