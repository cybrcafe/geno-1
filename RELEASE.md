# GENO-1 v18-pre2 · FM‑1 prerelease

**Experimental full firmware for manual selection on the M-VAVE FM-1.** The exact file has passed emulator tests only. No physical install, BLE link, USB handoff or stock restore of this build has been verified. Use the offline HTML to try the synth without changing an instrument.

| File | Purpose |
| --- | --- |
| GENO-1-v18-pre2.fwsc | Standalone FM-1 firmware, 611,118 bytes |
| GENO-1-v18-pre2-source.zip | Corresponding instrument and platform source, build scripts and notices |
| GENO-1-v18.html | Self-contained browser instrument with temporary saves |
| NOTICES.txt | Credits and licenses for the firmware and browser build |

SHA-256 for the firmware is `8a7c3a8b5eec13e14d21ab8fa14f3d366920e4f5f15f1ee75b60e13c3fde86fd`.

**Application identity** is now `FM-1_94801`. The host still reports 0.9 and module 18. Its About page shows `999d5fa+` for the local product setting. The new ID was free according to the Firmware Hub checker when tested. This does not reserve the number or indicate approval. Check the exact SHA-256 before use. See [identity evidence](docs/identity.md) in the source.

## Before changing an instrument

Back up the device and export wanted sounds first. Firmware changes can erase data. Have a verified original FM‑1 V15 restore image and recovery route ready. Read the [upstream installation guidance](https://github.com/joakimeriksson/fm1-dock/tree/999d5fa1482644dd336a53b0327edabd1b63f027), [stock return notes](https://thefirmwarehub.com/kb/) and [rescue guide](https://thefirmwarehub.com/tools/rescue/). Use only an updater that supports manual local FM‑1 packages and your current firmware and flash chip. If model, package, migration or recovery support is unclear, stay on the existing firmware. Respect every updater refusal.

Use stable power and a USB data cable. Close other MIDI clients. Select the verified full file manually. Keep power connected until completion. Check the GENO-1 home screen, host and module versions, a played note and saved-sound recall after reboot. The host documents OCT− held at power-up for USB rescue. Confirm the instrument and original V15 package independently before any restore. The hardware bootloader is outside this project.

## What changed and what was checked

The only platform change from v18-pre1 is the project product name. GENO-1 sound, controls, browser preview, artwork, BLE module, safety checks and the update loader are unchanged. Existing v18-pre1 assets remain valid for that earlier version.

- The exact package passed 57 fm1-live scenarios at 240 MHz with the emulated UC25HQ80 chip (0xB36014). Peak observed render cost was 59,488 ticks, with no observed render overruns or lost events. Module RAM used 274,644 of 278,528 bytes. Host application size was 431,104 of 581,564 bytes.
- Boot, immediate key and MIDI input, direct HOME, six active voices, GLO, Grow, Plant, ARP, Generate, Grid, Notes, ties, stop, synthetic preset migration and USB rescue were exercised. The Bluetooth module registered in simulation. Radio operation requires hardware.
- The simulated loader test applied the package to a stock V15 model and recovered the same final image after five interrupted writes. This covers the modeled loader stage. The real stock updater, bootloader handoff and restore remain unverified.
- Compared with v18-pre1, all 44 captured PCM streams matched byte for byte. Of 57 LCD captures, 56 matched exactly. The About screen identifies the modified build.
- The official fm1-dock CLI and web installers completed normal and resumed transfers on virtual ports, including the return to v18-pre1. Wrong boards, unrecognized loader IDs and an incorrect post-install identity were refused. Simulated transfer, loader testing and emulator boots were separate tests.
- The browser demo remains identical to v18-pre1. Its existing UI tests cover all nine modes, ten audio examples, save and overwrite guards, gene locks, preview, apply, undo and keyboard input.
