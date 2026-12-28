# Classic VGAMULTI

Install [VGAMULTI.COM](../firmware/0.9.3/VGAMULTI.COM) over D2:>MUSIC>VGAMULTI.COM using your image manager on a backup copy with the image offline. Keep the current Pico firmware and other files. The [optional clean image](../firmware/0.9.3/PICOHD.zip) replaces all four drives.

Launch VGAMULTI directly. VGA shows the 14-row track browser and live routing table. Atari composite shows the 16 source-channel meters. Use minus and equals to move, P or Return to play, R for random and L for loop. In random play, changing rows starts the chosen track.

## Before connecting a solo module

The original shared setup reserves channel 1 for the EMT-10 and 10 for RD-6. Launch can send Roland setup messages disabling SC-55 parts 1 and 10. Some songs also use part 16 for percussion. Save custom settings first. For a standalone SC-55, use VGAGM with normal part assignments. Selecting a profile does not undo changes on the module.

The new [profile rack](Profile-rack.md) remains accessible with A inside VGAGM. That shortcut opens a different interface. C selects the SC-55 there with firmware 0.9.3. Classic VGAMULTI uses C for channel navigation.

[Original player and routing reference](https://github.com/royedmund/Atari-XE-XEGS-BW-DOS/tree/3823e6216a59716bbddf589b93293d6daec8c1fd/PICO/experimental/VGA)
