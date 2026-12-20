<p align="center">
  <img src="docs/guide/geno-1-banner-closeup.jpg" alt="The engraved GENO-1 wordmark floats above a stone pedestal with green spheres">
</p>

# GENO-1 · Cyber Café · Symbiote

**[Download v20 · Symbiote](https://github.com/cybrcafe/geno-1/releases/tag/v20)** · [Firmware](https://github.com/cybrcafe/geno-1/releases/download/v20/GENO-1-Symbiote.fwsc) · [Complete source and offline player](https://github.com/cybrcafe/geno-1/releases/download/v20/GENO-1-Symbiote-Source.zip) · [SHA-256](https://github.com/cybrcafe/geno-1/releases/download/v20/GENO-1-Symbiote.sha256) · [Growth notes](SYMBIOTE.md)

A six-voice genetic synthesizer for the **M‑VAVE FM‑1**. Start with a glass bell, hold a chord and turn **Grow**. Each of the twelve branches takes the sound somewhere different. Plant a change you like and it becomes the starting point for the next twelve.

**[Play Symbiote on itch.io](https://cyber-cafe.itch.io/geno-1)** · [Previous v19 player](https://cybrcafe.github.io/geno-1/try/) · **[Cheat sheet](docs/CHEAT-SHEET.md)** · **[Learn the controls](docs/PLAYING.md)** · **[Write a phrase](docs/PHRASES.md)** · **[FM‑1 installation and recovery](docs/FIRMWARE.md)**

<p align="center">
  <a href="docs/PLAYING.md"><img src="docs/guide/home.png" width="240" alt="HOME with Glass Wake, Grow at zero and six voices"></a>
  <a href="docs/PLAYING.md#grow-and-plant"><img src="docs/guide/grow.png" width="240" alt="Grow with branch 06 growing at 54 percent"></a>
  <a href="docs/PHRASES.md"><img src="docs/guide/reply.png" width="240" alt="A 32-step call and response in D minor"></a>
</p>

<p align="center"><sub>HOME · Grow · Generate — native 240 × 240 LCD captures from fm1-live</sub></p>

**Controls since v18.** From HOME, **SEL** opens Grow and **EDIT** opens Genes. In Genes, **SEL** toggles the focused lock and **EDIT** returns to Grow. Published v18-pre2 uses the previous layout (EDIT for Grow and Plant, SEL for Genes).

## Hear it in a minute

1. Open [Symbiote](https://cyber-cafe.itch.io/geno-1) and enable audio. To play offline, open GENO-1-Symbiote.html from the [source ZIP](https://github.com/cybrcafe/geno-1/releases/download/v20/GENO-1-Symbiote-Source.zip). The GitHub Pages player and the root HTML retain v19. The instrument runs in your browser. Its saves disappear on reload.
2. With your volume low, hold **A + D + G** for an F major chord. Drag **K1** up to about 60%, then turn **ALGORITHM** to hear different branches. Use **← / →** to switch sounds.
3. Release the keys and click **Lead · Reply** below the keyboard. Listen for the answer at step 17. Press **PLAY** to stop. The example picks a sound and previews a phrase. Your sequence changes only if you hold **EDIT** to apply it.

## Three ways in

| I want to… | Try this |
| --- | --- |
| Find a sound | Turn **PRESETS** or open **GLO** to audition [100 factory sounds in seven families](Atlas.csv). There are 28 separate user seed slots. |
| Change its character | [Grow and plant](docs/PLAYING.md#grow-and-plant) a branch or use **EDIT** to open Genes and **SEL** to lock individual values across **48 genes**. |
| Make a part move | [Generate a phrase](docs/PHRASES.md#call-and-response), edit three parts across 64 steps, or [arm the arpeggiator](docs/PHRASES.md#held-key-arp) and play a chord without starting PLAY. |

**New in v19:** A, B and C can each play a different sound. With REC off in SEQ, hold **SEQ + turn K3** to choose the part, then **SEQ + turn PRESETS** to choose its sound. All three default to **Follow Main**.

## Previous v19 downloads

> [!WARNING]
> This is experimental **full FM‑1 firmware**. We installed v20 over GENO-1 on one B36014 FM-1. Direct migration from stock and stock restoration remain untested on this build. Read the [backup, install and recovery guide](docs/FIRMWARE.md) before changing an instrument. **SAVE stores a sound only. Patterns are temporary.**

[Release notes](https://github.com/cybrcafe/geno-1/releases/tag/v19) · [Firmware · 611,118 bytes](https://github.com/cybrcafe/geno-1/releases/download/v19/GENO-1-v19.fwsc) · [Source ZIP](https://github.com/cybrcafe/geno-1/releases/download/v19/GENO-1-v19-source.zip) · [SHA-256](https://github.com/cybrcafe/geno-1/releases/download/v19/GENO-1-v19.sha256) · [Notices](https://github.com/cybrcafe/geno-1/releases/download/v19/NOTICES.txt)

GENO-1 boots directly from the standalone package. A prior Dock install is unnecessary. The application reports `FM-1_94801`. Verify the file by hash and read the [release notes](RELEASE.md). The [earlier pre1 release](https://github.com/cybrcafe/geno-1/releases/tag/v18-pre1) reports `FM-1_949`.

## Source and credits

Cyber Café created the [instrument, presets and phrase generator](modules/geno1), [original project artwork](art) and [browser adapter](web). The hardware host, board support, loader, fallback sine and Bluetooth module derive from [fm1-dock](https://github.com/joakimeriksson/fm1-dock/tree/999d5fa1482644dd336a53b0327edabd1b63f027) by Joakim Eriksson and contributors, built on zvenson’s Dinghy and the Felucca / SLOOP platform. BLE MIDI includes work from w0ts’s Optimist. GENO-1 is independent of M‑VAVE.

[Build and test](BUILDING.md) · [Release evidence](RELEASE.md) · [Platform credits](dock/LICENSING.md) · [Component and font notices](NOTICES.txt) · [GPL-3.0-only](LICENSE)

GENO-1 is distributed without warranty. Separate component and font licenses apply as detailed in the notices.
