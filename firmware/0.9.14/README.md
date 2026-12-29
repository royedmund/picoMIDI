# 0.9.14 · Pico 2 W GUI preview

> **DESK recovery notice** — The original 0.9.14–0.9.16 launcher can truncate selected programs. Before launching anything, install the [corrected DESK.COM](../0.9.16/desk-fix/DESK.COM) in D2:>TOOLS. Restore affected programs from clean copies or use a corrected factory image on a spare card. Back up all four drives first. The firmware alone cannot fix this.

Back up the SD card and check **PICOUPD READY** with an A/B target slot. This package assumes an existing A/B setup. It contains no standalone UF2.

1. Download [ATARISIO.UPD](ATARISIO.UPD) into the physical SD card's UPDATE folder. End Wi-Fi sharing, run PICOUPD and confirm candidate 000.009.014. Keep power on during installation and restart. Check the new version and active slot.
2. **Already on the 0.9.13 desktop?** Keep the existing applications and image. This firmware adds General MIDI backing to MIDIBEAT.
3. For earlier installations import [picoMIDI-D2.zip](picoMIDI-D2.zip) into the corresponding D2 directories in an offline copy of your image. Run DESK from BW-DOS. See [application controls](../../sdk/Applications.md).
4. Only for a spare card, [PICOHD.zip](PICOHD.zip) holds the complete 0.9.13 factory image. Replacing your image replaces all four drives. Keep physical MIDI, profiles, lessons and network settings separately.

The D2 executables and factory disk are the verified 0.9.13 builds. The updated D2 guide describes 0.9.14. The three terminal banners on that disk retain 0.9.13. Check the firmware version on the Pico rather than a terminal banner.

[Checksums](SHA256SUMS) · [Disk manifest](MANIFEST.json) · [Software checks](tests.txt)

Hardware acceptance is pending. Test with a backup. Launch VGAGUI from DESK, exit and reopen DESK, try OPTION in VGAGM, then play a short mixed file in MIDIBEAT. Check that M mutes only the RD-6 and verify a saved copy. Disable channel 10 on the separate GM receiver to avoid double triggering.
