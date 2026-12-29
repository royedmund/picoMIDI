# picoMIDI application standard

All new applications must use the shared picoMIDI SDK. Read [the SDK contract](sdk/README.md) and [the PD1 display guide](sdk/Display.md) before implementing an Atari or Pico client.

- Use the common foreground SIO transport for all Atari–Pico communication. Use the SDK call for the service or add it centrally, with BASIC and ca65 documentation. Do not duplicate DCB or SIOV loops in applications.
- Use PD1 for Pico-driven Atari panels. Reuse sdk/pd.h on the Pico and sdk/panel.inc in ca65. Keep application state and routing out of the renderer. Use existing service payloads for non-display operations.
- Preserve compatibility with shipped clients and firmware. Document new service IDs, ownership, packet sizes, failure handling and shutdown. Never silently change an existing wire format.
- Add producer tests and exercise the client with valid, malformed and failed replies. Check that exit restores video. Run bash tests/run.sh and the applicable client tests. Distinguish emulator results from physical hardware observations.
- Keep release binaries and their checksums together. Never commit Wi-Fi credentials, private MIDI files or local build directories.
