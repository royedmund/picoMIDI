# Pico 2 W • Startup display bench test 0.9.7

This build keeps the 0.9.6 RD-6 controls and the existing VGA8 wiring. Use your working SD card after backing it up. No replacement PICOHD.IMG is needed.

1. If PICOUPD failed with error 05, exit. Do not force the update. Use the [standalone Pico 2 W UF2](../firmware/0.9.7/atari_sio_updater.uf2) for this test. With power off, isolate the Atari and other supplies. Hold BOOTSEL while connecting USB, then release and copy the UF2 to the Pico boot drive. Let the Pico restart. This changes firmware and does not provision an A/B layout.
2. With the screen powered, look for v0.9.7 at cold start. Record FLASH and PICOUPD if visible. The Pico checks for progress in both sync and pixel DMA after SD startup. If VGA failed or either stream stalled, it retries once. Activity inside the Pico cannot prove the monitor locked.
3. With power off reconnect your usual setup. Start the Pico before the Atari. If startup VGA is still blank, launch VGAGM and press Esc after the player appears. The player now restores the cached diagnostics using its running display.
4. For independent Atari diagnostics, import [PICOUPD.COM](../firmware/0.9.7/PICOUPD.COM) into D2:>TOOLS using the image manager on a backup copy, or put it in a separate writable folder. Run this 0.5 client with 0.9.7 firmware. Read VGA BOOT and FLASH AT BOOT. No newer update file or install confirmation is needed for this check. Press Esc to exit. Earlier firmware leaves both fields blank.

| VGA BOOT | Reading |
|---|---|
| STARTED | Both DMA streams advanced on the first check |
| RETRIED OK | Both advanced on a second attempt |
| GPIO BUSY | The driver declined to take a pin already in use |
| CLOCK LOW | System clock below the VGA driver's minimum |
| DMA BUSY / PIO BUSY | Required hardware resource unavailable |
| SCAN STALLED | Retry started but one or both streams failed to advance |

| FLASH AT BOOT | Reading |
|---|---|
| NO BOOT INFO / OUTSIDE A/B | ROM information unavailable or firmware booted outside the expected pair |
| DISABLED / PAIR MISSING | Updates disabled or no matching partner found |
| BOOT FAILED / TARGET FAILED | Boot acceptance or destination checks failed |
| A -> B READY / B -> A READY | Inactive slot passed boot checks. Package preflight still applies |

These fields describe the current boot, not the installation that preceded it. Error 05 means no safe target passed all checks. Do not erase flash or change partitions based on this error alone. The new diagnostic byte is read-only and cannot authorise a flash operation. Port, clock and slot checks are unchanged.
