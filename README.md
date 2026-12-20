# GENO-1

A six-voice genetic synthesizer for the M‑VAVE FM‑1 from Cyber Café. Pick a seed, listen to twelve related branches, then plant the one you like. Shape a sound directly with 48 editable, lockable genes. The sequencer can play three parts with held notes, counterlines and call and response.

![GENO-1 HOME](docs/home.png) ![Generate a phrase](docs/phrase.png) ![Step grid](docs/spheres.png)

## Play it

Get the [prerelease files](https://github.com/cybrcafe/geno-1/releases). Open **GENO-1-v18.html** in a modern browser, or download this source and open **index.html** directly. Click a key or one of the ten phrase examples to start audio. You can play on the computer keyboard starting at A, W, S, E, D. Left and right arrows change sounds. Use the ± buttons, wheel or drag a knob label. Browser saves last until reload.

**Hardware prerelease for experienced FM‑1 owners.** Read [the release and recovery notes](RELEASE.md) first. This exact firmware has only been tested in simulation. The five-digit application ID is `FM-1_94801`. See [how it was checked](docs/identity.md). Never identify it, auto-update it or select a recovery package by USB number alone.

## Find a sound

- **PRESETS** steps through sounds. **GLO** opens the browser. ALGORITHM chooses All, User or one of seven families. Turn SELECT, hold PLAY to audition, then tap SEL to load or GLO to back out. See the [100-sound catalogue](Atlas.csv).
- **HOME** puts Grow, Mutate, Space and Voices on K1–K4. PLAY switches between keyboard and branch audition. From EDIT, pick a branch with ALGORITHM. Plant the current sound with EDIT. Grow returns to zero. Hold EDIT there to undo.
- **SEL** opens Genes. ALGORITHM chooses a group, K1–K4 change the four visible genes and SELECT chooses the gene to lock or unlock with SEL.
- **SAVE** opens the user slots while stopped. SELECT chooses U01–U28. SAVE commits and asks again on an occupied slot. GLO cancels. SAVE stores a sound. Patterns are volatile.

## Make a phrase

Hold ARP to arm held-key arpeggiation. Hold a chord to run it, then release all keys to stop. In ARP, K1–K4 set tempo, rate, gate and order. ALGORITHM jumps rate groups. There are 40 rates. Hold SEL for the pattern options.

From SEQ, hold SEL to generate. ALGORITHM chooses a style, SELECT chooses a seed and EDIT cycles arrangements. K1–K4 set root, scale, length and rests. Try Lead with Reply and 32 steps. The response enters at step 17. Shorter loops of 16 steps or fewer play the call. PLAY previews, hold EDIT to apply, tap SEL to undo and SEQ to return.

Tap SEQ to switch between Grid and Notes. Hold SEQ and turn K3 to change part or K4 to change note duration.

## How it is built

GENO-1 provides the [synth, factory sounds, arranger and interface](modules/geno1), [art layers and generators](art) and [browser adapter](web). The standalone package boots directly into GENO-1. A prior Dock installation is unnecessary. Its underlying host, board support, update loader, fallback sine and Bluetooth module come from [fm1-dock](https://github.com/joakimeriksson/fm1-dock/tree/999d5fa1482644dd336a53b0327edabd1b63f027), on Dinghy and the Felucca / SLOOP platform. BLE MIDI uses contributions from Optimist.

Read [building and testing](BUILDING.md), [upstream credits](dock/LICENSING.md), [notices](NOTICES.txt) and the [GNU GPL version 3](LICENSE). The GENO-1 instrument is GPL-3.0-only. Separate component and font terms apply. Cyber Café created the original project artwork and emblem. This independent project is unaffiliated with M-VAVE.
