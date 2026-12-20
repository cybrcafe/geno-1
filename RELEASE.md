# GENO-1 v20 · Symbiote · 20 December 2026

Turn Grow to extend the twelve branches. Mutate changes the way the veins fork. Plant contracts the creature into a new seed. The audio engine, presets, control mappings and save format are unchanged from v19.

The included build was flashed over an existing GENO-1 installation on one FM-1 with a B36014 chip. It restarted with GENO-1 active. The instrument owner confirmed operation. The running module reported 334,964 bytes of code plus data and 275,912 bytes of static RAM. Its internal v18 module label and FM-1_94801 product ID are shared by other builds. Verify the package by SHA-256 before use.

Read the [installation and recovery guide](docs/FIRMWARE.md). The current package has not been tested for a direct stock migration, an interrupted update or a return to stock. No warranty is provided.

The original project sprite authoring script and native input PNGs are included. There is no dependency on the promotional scene. The source carries the original firmware code and complete component notices. Packaging updates the release documentation, removes local file metadata from the growth sprites, and changes the browser title and footer. [Build instructions](BUILDING.md) · [Licenses](NOTICES.txt)

## Earlier release on GitHub

### GENO-1 v19 · Per-part sounds

A, B and C can each use Follow Main, any of the 100 factory presets, or an occupied user seed. With REC off, hold SEQ and turn K3 to select the part, then hold SEQ and turn PRESETS to pick its sound. The browser also has Sound − / + buttons.

Changing a part does not alter its notes, the other parts, the arp or the live keys. Already-held notes finish on their previous sound. All three share the main effects and six-voice limit. Assignments are temporary; SAVE still saves a sound, not a sequence.

Verified with the FM-1 device emulator (B36014), both browser players and audio comparison tests. Follow Main reproduces the v18 reference audio. The user bank format is unchanged. See [the sequencer guide](docs/PHRASES.md) and [installation/recovery guide](docs/FIRMWARE.md).

Previous release notes: [v18](https://github.com/cybrcafe/geno-1/releases/tag/v18).
