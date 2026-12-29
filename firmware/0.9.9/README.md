# picoMIDI 0.9.9 · Pico 2 W and Atari XE/XEGS

Keep your FAT32 card and PICOHD.IMG. Back up your existing client and data. Check [SHA256SUMS.txt](SHA256SUMS.txt) before installation.

## Choose one firmware path

- **PICOUPD READY with a target slot** — Use [ATARISIO.UPD](UPDATE/ATARISIO.UPD). Start WIFISYNC on the Atari, wait for READY, then upload to the physical SD card as UPDATE/ATARISIO.UPD. On 0.9.7 create UPDATE first. Close sharing with SELECT, run D2:>TOOLS>PICOUPD.COM, verify candidate 0.9.9 and confirm. Keep both devices powered through restart. Verify the new version and active slot on VGA.
- **Standalone Pico 2 W outside A/B** — Use the [standalone UF2](BOOTSEL/picoMIDI-0.9.9-pico2w.uf2) via USB BOOTSEL only for a standalone installation. To enable wireless updates instead, follow the [A/B setup guide](../0.9.8/README.txt) first. Stop on unexpected slot errors or an unknown flash layout.

For Wi-Fi staging from the repository root, replace PICO_IP with the address on WIFISYNC. The older staging script defaults to the older package, so pass the explicit 0.9.9 path.

```powershell
python .\firmware\0.9.8\Windows\stage.py PICO_IP .\firmware\0.9.9\UPDATE\ATARISIO.UPD
```

## Install the Atari client

Copy [VGAGMFIX.COM](Atari/VGAGMFIX.COM) to D2:>MUSIC and run VGAGMFIX. The factory build calls the same program VGAGM.COM. The separate test name lets you keep the old copy. Firmware alone does not update the Atari program.

Use Tab to toggle Player and Files. The Atari continues to show all 16 channel assignments. See [controls](../../docs/VGAGM.md) and [SDK examples](../../sdk/README.md).

The hardware photos show the Atari panel and VGA player during playback. They also show 0.9.8 active in slot A and the 0.9.9 update in progress. They do not verify the final slot confirmation or rollback.
