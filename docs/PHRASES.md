[GENO-1](../README.md) / Phrases and ARP · [Playing](PLAYING.md) · [Hardware guide](FIRMWARE.md)

# Write a phrase, then play it

The sequencer has three parts: **A**, **B** and **C**. All follow the main sound by default. In v19, each part can use its own factory preset or saved seed. One step is a sixteenth note. At 120 BPM, sixteen steps take two seconds. The screen captures below come from the v18-pre2 emulator at 240 × 240.

[Reply](#call-and-response) · [Arrangements](#develop-an-idea) · [Grid and Notes](#notes-and-grid) · [Record a held note](#record-two-notes-and-hold-the-first) · [ARP](#held-key-arp)

**Context shortcuts.** In v18, tap SEL from the main SEQ or ARP page for Grow, or EDIT for Genes. Hold SEL for Generate or Shape. Inside Generate, EDIT still cycles arrangements or applies a phrase, and SEL still undoes Apply. In Shape, SEL goes back.

**Start stopped.** Turn off step recording and disarm ARP. Keep a note of any sequence you want to reconstruct later. Sequences are temporary and SAVE stores only the sound.

## Call and response

![Lead in D minor, 32 steps and Reply 16](guide/reply.png) ![Applied phrase with the SEL Undo prompt](guide/applied.png)

<details>
<summary>View both LCDs at 2×</summary>

<img src="guide/reply.png" width="480" alt="Lead in D minor, 32 steps and Reply 16">

<img src="guide/applied.png" width="480" alt="Applied phrase with the SEL Undo prompt">

</details>

1. Tap **SEQ**. Hold **SEL** for about half a second and release to open **Generate**.
2. Turn **ALGORITHM** to **LEAD** and **SELECT** to **01**. Set **K1** to **D3**, **K2** to **MINOR**, **K3** to **32** and **K4** to **FULL**.
3. Tap **EDIT** until the screen reads **REPLY 16**. From ATLAS this takes four taps. The number 16 tells you how long each side has before the next entrance.
4. Press **PLAY** to preview. Part A plays the first 16 steps in white. Part B answers at step 17 in green. Press PLAY again to stop. Change SELECT to hear another version, then dial back to 01 to recover the first one.
5. To discard the preview, tap **SEQ**. To keep it, **hold EDIT** for at least 450 ms and release. Look for **APPLIED / SEL UNDO**. Tap **SEQ** to return to the editor and **PLAY** to run the applied loop.
6. To undo, stop playback, reopen Generate with **hold SEL**, then **tap SEL** while **SEL UNDO** is available. This restores the previous pattern and length. Do it before changing notes, holds or loop length. Another Apply replaces the undo snapshot.

**Match the browser example.** The **Lead · Reply** button loads **F67 Halo Saw** with Lead, seed **53**, **A3**, Minor, 32 steps, Full and Reply. The screenshots above use the simpler seed 01 exercise. The ten browser examples change the sound and start a preview. They leave your sequence intact until Apply.

| Length | What Reply plays |
| --- | --- |
| 8–16 | Call only. The screen says CALL ONLY. |
| 17–31 | A full call and the beginning of the answer |
| 32 | A at 01, B at 17 |
| 48 | A at 01, B at 17, A at 33 |
| 64 | A at 01, B at 17, A at 33, B at 49 |

## Develop an idea

Choose **Bass**, **Lead**, **Pluck**, **Keys** or **Drift** with ALGORITHM. SELECT chooses a repeatable seed from 1 to 999. The phrase seed controls the notes and rhythm independently of the sound selected with PRESETS. Write down the sound, style, seed, form, root, scale, steps and rests to recreate a generated idea. Include tempo and gate to match its timing.

| Tap EDIT in Generate | Listen for |
| --- | --- |
| Atlas | The original phrase family. Pluck with seed 01 shows **LEGACY 01**. |
| Solo | One melodic line |
| Counter | An independent second rhythm and contour |
| Harmony | Simultaneous pitches with supporting lower or upper notes |
| Reply | Alternating 16-step phrases |
| Canon | An imitation entering three or five steps later |
| Orbit | A moving figure around a sustained root |

K2 cycles Minor, Dorian, Major, Phrygian and Harmonic Minor. K3 sets **8–64** generated steps. K4 moves from **Full** through **Light** and **Open** to **Sparse**. Try switching between Counter and Harmony while keeping the other settings fixed.

## Notes and Grid

![Notes showing the first three-step note on part A](guide/notes.png) ![Grid with editing cursor 01 and playhead 09](guide/grid.png)

<details>
<summary>View both LCDs at 2×</summary>

<img src="guide/notes.png" width="480" alt="Notes showing the first three-step note on part A">

<img src="guide/grid.png" width="480" alt="Grid with editing cursor 01 and playhead 09">

</details>

**Notes** scrolls a 16-cell window across the pattern. **Grid** shows all 64 positions in eight rows. Read left to right, then down. A bright sphere marks an attack, a horizontal line carries a held note and a dim cell is a rest. Darker cells sit beyond the active length. Tiny ticks below a position show attacks in other parts. **STEP** is the editing cursor and **PLAY** is the moving playhead. The pictures show the same applied phrase.

| Action with REC off | FM‑1 controls |
| --- | --- |
| Switch views | Tap **SEQ** while already in the editor |
| Select a step | Turn **SELECT**. **ALGORITHM** moves by eight when the pattern is longer than eight steps. |
| Enable or clear a step | Hold **SEQ** and release without turning a knob. Enabling recalls that cell’s last pitch, or C4 if empty. |
| Set pitch | Turn **K4** on the chosen step |
| Choose A, B or C | Hold **SEQ**, turn **K3**, then release |
| Choose the selected part’s sound | Hold **SEQ**, turn **PRESETS**, then release |
| Extend or trim a note | Hold **SEQ**, turn **K4**, then release |
| Move playback to the cursor | Hold **SEQ** and turn **SELECT** while playing |
| Set tempo, loop length and gate | **K1** 45–220 BPM, **K2** 1–64 steps, **K3** 10–95% |

In the browser the **Part**, **Sound − / +**, **Hold − / +** and **Seek** buttons perform the two-control gestures. **Hold SEQ alone changes a step** when REC is off. Use a short tap to change views.

### Give each part a different sound

With **REC off**, hold **SEQ** and turn **K3** to select **A**, **B** or **C**. Then hold **SEQ** and turn **PRESETS** to pick that part’s sound. **Follow Main** is the default: it uses the patch under the live keys. Turn backward from the first factory preset to get back to Follow Main. The part sound can be one of the 100 factory presets or an occupied user slot; the LCD shows its name. In the browser, use **Sound − / +** next to the Part button.

Changing a part’s sound does not rewrite its notes or affect other parts, the arp or the live keys. The next note uses the new sound, and held notes keep the previous sound. The three parts share the main effects and voice limit. Like the sequence, sound assignments last until restart; **SAVE** still saves only a patch.

### Record two notes and hold the first

![A four-step C4 with continuations on steps 02 to 04](guide/held.png)

<details>
<summary>View the LCD at 2×</summary>

<img src="guide/held.png" width="480" alt="A four-step C4 with continuations on steps 02 to 04">

</details>

The picture shows the four-step hold on part A. Try the exercise below on **part B** of the starting eight-step pattern so you can hear the new line against A. It replaces the eight steps of B.

1. With REC off, set the length to **8**, choose **B** with **SEQ + K3** and select step **01**.
2. Tap **REC**. Play **C4**, then tap **SEQ** three times for rests. Play **A3** and enter three more rests. The cursor wraps to 01. At octave zero, the browser keys for those notes are **G** and **D**.
3. Tap **REC** to leave recording. Hold **SEQ** and turn **K4** up three clicks, or click the browser’s **Hold +** three times. Check for **B X04**.
4. Tap **PLAY**. C4 should attack once, continue through the next two full steps and release according to the gate on step 04. A3 enters on 05. Tap **SEQ** to see the same line in Grid.

**During REC**, each key press writes a note and advances. Tap SEQ for a rest and advance. Hold SEQ to change views. A step’s duration is edited after recording. A long note can cover later attacks in its part. Shorten it to reveal them again. Editing a continuation splits the original note at that cell.

## Held-key ARP

![Pin Rush playing three held keys at an eighth-note rate](guide/arp.png) ![Shape showing a Pin Rush pattern with Root, Open and Held](guide/shape.png)

<details>
<summary>View both LCDs at 2×</summary>

<img src="guide/arp.png" width="480" alt="Pin Rush playing three held keys at an eighth-note rate">

<img src="guide/shape.png" width="480" alt="Shape showing a Pin Rush pattern with Root, Open and Held">

</details>

1. Stop SEQ. Hold **ARP** for at least 450 ms and release. Look for **ARMED / HOLD KEYS**. Leave PLAY off.
2. Hold a chord. The first key starts the pattern. Release every key to stop the notes. ARP stays armed for the next chord, even if you switch pages.
3. Set **K1** to 120 BPM, **K2** to 1/8, **K3** to 70% and **K4** to **PIN RUSH**. Listen for the repeating anchor with one to three moving notes between returns.
4. Hold **SEL** to open Shape. Use **ALGORITHM** or **K4** for pattern and **SELECT** for seed 1–99. For the shaped patterns, **K1** chooses Root, Fifth or Octave, **K2** chooses Tight, Open or Wide, and **K3** chooses Held, Dusk, Lift or Turn. Tap **SEL** to go back.
5. Release the keys. Hold **ARP** again and release to disarm. To use explicit transport instead, tap **PLAY** from the stopped ARP page, hold keys to supply notes and tap PLAY again to stop.

**Orders.** Up, Down, Up/Down and Played use the held chord directly. Pin Rush, Pedal, Cross, Offbeat and Hook use the Shape controls.

**Rates.** There are 40 choices. Turn **ALGORITHM** on the main ARP screen to jump between groups and **K2** to step through them. A short ARP tap from another page opens ARP. Once there, a short tap jumps from conventional values to **5:1** or from the odd groups back to **1/8**. Holding ARP changes its armed state.

| Display | Timing |
| --- | --- |
| 1/8, 1/8. and 1/8T | Straight eighth, dotted eighth and eighth-note triplet |
| 5:1 or 7:2 | Five subdivisions of one quarter-note beat or seven across two beats |
| 5/16 | One interval lasting five sixteenth notes |

ARP and SEQ share tempo, gate and transport. Starting SEQ with PLAY while held-key ARP is armed hands control to SEQ. To avoid an unexpected start, release the chord and disarm ARP first. If PLAY stops an existing transport while entering a preview, press it again to hear the preview.

[Rate table](../modules/geno1/rates.h) · [Gesture handling](../modules/geno1/module.c) · [Arrangements](../modules/geno1/arrange.inc) · [Timing and gates](../modules/geno1/rhythm.c)
