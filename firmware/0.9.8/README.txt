picoMIDI | Pico 2 W | One-time A/B setup and first Wi-Fi update
Experimental hardware test, 29 December 2026

Start here
Use only with the dedicated 4 MB Raspberry Pi Pico 2 W running picoMIDI.
The two UF2 files change internal flash. Back up your SD card, existing
firmware and any custom flash data before starting. A spare Pico 2 W is the
safest first test. Keep the current system intact as your recovery option.
You can also read these instructions without executing any file.

Read PICOUPD on the VGA startup screen. VGA READY alone is not sufficient.
- READY / target A or B on 0.9.7 means skip both BOOTSEL files.
- OFF / outside A or B on the ordinary 0.9.6 or 0.9.7 installation is
  the setup covered below. If you have a custom partition layout or a
  different error, stop and check the existing layout first.
- Do not repeat partitioning for future updates. Do not erase all flash.

1. Prepare the physical SD card once
Power down. Keep the existing FAT32 card and PICOHD.IMG unchanged.
Create an empty UPDATE directory at the physical card root if missing.
Back up a previous ATARISIO.UPD. Allow at least 2 MiB free.
Keep this kit's UPDATE/ATARISIO.UPD on the PC for the Wi-Fi test.
Keep your existing SSID and password in WIFI.CFG. Set the two options
in the [NETWORK] section, replacing old values, saving as plain text.

[NETWORK]
FILE_MANAGER=YES
WIRELESS_UPDATE=YES

Do not send your WIFI.CFG to anyone. Use a trusted private LAN. The WF2
transport is plaintext and has no login. Do not expose TCP 2350 to the
Internet. Run WIFISYNC only during a transfer. SELECT closes sharing.
Set WIRELESS_UPDATE=NO if you want to disable future wireless staging.

The 0.9.6 disk already contains the supplied Atari programs on D2 in TOOLS.
The copies under Atari are spares, not PC executables. Never run them on
Windows. There is no need to replace your disk or copy the COM files if present.

2. Provision internal flash once (skip if already READY)
Disconnect Atari power and all other connections to the board. Do not
power from both USB and the interface. Use a USB data cable and stable power.
a. Hold BOOTSEL while connecting USB. Release it once the drive appears.
   Copy only BOOTSEL/1-TABLE.UF2 to the Pico drive. Let it finish.
   This replaces the old boot layout. The app cannot run until step b.
b. Disconnect and re-enter BOOTSEL. This reboot loads the partition table.
   Copy only BOOTSEL/2-PICO97.UF2. Wait for the write and reboot to finish.
   This is the verified non-trial 0.9.7 firmware, with Wi-Fi built in.
c. Disconnect USB. Refit the board with all power off. Insert the prepared
   SD and boot normally. Confirm v0.9.7, SD mounted, active A or B and
   PICOUPD READY / target opposite slot. Verify BW-DOS and D1 normally.
   If the slot check fails, stop and record the exact boot screen.
   If interrupted after a successful table write, return to BOOTSEL and
   repeat the firmware step, not the partition step.

3. Transfer 0.9.8 over Wi-Fi
Run D2:>TOOLS>WIFISYNC.COM. Wait for READY and an IP address. Leave it open.
Use your Windows Wi-Fi File Manager, choose SD UPDATE and upload only
UPDATE/ATARISIO.UPD from this kit. Alternatively with Python 3.9+ run this
from the extracted kit directory in PowerShell (no extra modules needed).

python .\Windows\stage.py

Enter the private IP shown on the Atari. Check the target, running version
and candidate. Confirm only if you intend to replace the SD update file.
The script uploads only. No automatic flash or reboot. Use one client at a
time. If the upload fails, do not install. Keep any recovery files intact.
After successful upload, press SELECT on the Atari to close WIFISYNC.

4. Install locally
Run D2:>TOOLS>PICOUPD.COM. Expect installed 000.009.007, proposed 000.009.008.
Only press Y after successful preflight. Keep both devices powered throughout
writing, verification and restart. Wait for D1 and the Atari cold start.
Confirm v0.9.8 and the opposite active slot. Power cycle only after completion
to confirm the version persists. If it rolls back or shows an error, record
both screens and stop. Do not force an installation or delete recovery files.

Future updates
Use steps 3 and 4 with a trusted, strictly newer picoMIDI Pico 2 W trial
package. You can pass the new file as the second argument after the IP:
python .\Windows\stage.py 192.168.1.25 D:\Downloads\ATARISIO.UPD
Use your actual IP. 0.9.8 adds UPDSTATUS for the cached boot slot check,
creation of a missing UPDATE folder during authorised staging, and CRC
read-back before replacing the SD package. These changes take effect AFTER
0.9.8 is installed. A successful upload alone does not verify an installation.

Source and checks
The ZIP contains Source/picoMIDI-098.patch, cumulative against royedmund/picoMIDI commit
57e4eadf48c1b9a6634558d7d230a10c1b42e7df. It includes the VGAGM changes.
Do not apply over the previous patch. Source/partitions.json is the pinned
platform Wi-Fi layout, two 1 MiB slots starting at 64 KiB and 1088 KiB.
The SDK and picotool version used was 2.3.0. The trial package was built
with ATARI_UPDATE_TBYB=ON. BOOTSEL firmware uses OFF. Both target pico2_w.
The 0.9.7 binary is identical to the previously provided 0.9.7 UF2.
The desktop transfer code uses the pinned project's Wi-Fi Python tools.
Run python Source/test_stage.py for a simulated upload without hardware.
SHA256SUMS.txt lists file integrity checks. These checks are not signatures.
No physical installation or over-the-air transfer has been performed here.
