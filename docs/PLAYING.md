[GENO-1](../README.md) / Playing · [Phrases and ARP](PHRASES.md) · [Hardware guide](FIRMWARE.md)

# From a factory sound to your own seed

**v18 controls.** From HOME, **SEL** opens Grow and **EDIT** opens Genes. In Genes, **SEL** toggles the focused lock and **EDIT** returns to Grow. Published v18-pre2 uses the previous layout (EDIT for Grow and Plant, SEL for Genes).

These steps work on the FM‑1 panel and in the [offline browser instrument](../index.html). Every LCD image in this guide is a native 240 × 240 capture from fm1-live. The examples start with fresh settings. A saved instrument may open on a different sound.

[Find a sound](#find-a-sound) · [Grow and plant](#grow-and-plant) · [Gene locks](#keep-one-detail-fixed) · [Save](#save-and-recall) · [Shortcuts](#browser-shortcuts)

**SELECT is a knob. SEL is a button.** Turn SELECT to move a highlight and tap SEL to act on it. The four labels across the bottom correspond to K1 through K4 from left to right. To hold a button, keep it down for about a second, then release. Tap **HOME** to get back to the performance controls. Stop playback separately with **PLAY**.

## Find a sound

![HOME with F01 Glass Wake](guide/home.png) ![GLO in Pads with F09 Pale Vapor highlighted](guide/presets.png)

<details>
<summary>View both LCDs at 2×</summary>

<img src="guide/home.png" width="480" alt="HOME with F01 Glass Wake">

<img src="guide/presets.png" width="480" alt="GLO in Pads with F09 Pale Vapor highlighted">

</details>

**Fast switching.** Turn **PRESETS** in normal use. Each detent steps through F01–F100 and the occupied user slots, skipping empty ones. You can change sounds while a sequence plays. End step recording first. Returning with PRESETS can bring back unsaved edits from this session.

**Listen before loading.** Stop playback, disarm ARP and end recording. Try this from F01.

1. Tap **GLO**. Turn **ALGORITHM** to **PADS** and **SELECT** to **F09 Pale Vapor**.
2. Hold **PLAY** for a single preview note. Release PLAY to restore the patch you were playing.
3. Tap **GLO** to go back without loading. Alternatively, tap **SEL** after releasing PLAY to load the highlighted sound from the factory or saved bank. This replaces that slot’s temporary edits.

The preset list has **ALL**, **USER** and seven factory families. The [catalogue](../Atlas.csv) lists every sound by number, family and name.

| Family | Sounds | Starting point |
| --- | ---: | --- |
| Bass | 18 | F24 Acid Teeth |
| Pads | 18 | F45 Flux Choir |
| Keys | 16 | F01 Glass Wake |
| Leads | 18 | F67 Halo Saw |
| Plucks | 12 | F75 Koto Dust |
| Textures | 10 | F89 Hollow Wire |
| FX | 8 | F97 Beam Rise |

## Grow and plant

![Branch 06 with Grow at 54 percent](guide/grow.png) ![The planted sound at zero Grow on branch 01](guide/planted.png)

<details>
<summary>View both LCDs at 2×</summary>

<img src="guide/grow.png" width="480" alt="Branch 06 with Grow at 54 percent">

<img src="guide/planted.png" width="480" alt="The planted sound at zero Grow on branch 01">

</details>

In the Symbiote build, the bright filaments reach the glass at maximum Grow. Turning Mutate makes them curl and branch. The green ports remain selectable throughout.

A **seed** stores the starting sound. Its twelve **branches** are related variations. **Mutate** controls how far those variations can stray. **Grow** chooses how much of the selected variation you hear.

1. Load **F01 Glass Wake** and tap **SEL** to open Grow. With the transport stopped, use a short **PLAY** tap if necessary to select **KEYS**. All keys now play the selected branch.
2. Turn **ALGORITHM** to **BR 06**. Hold a chord and raise **K1** slowly to **54%**. Switch branches while keeping the same chord. Return to 06 to match the picture.
3. Release the chord. **Tap SEL again** to plant the sound at the current amount. Grow returns to **0%** and the branch indicator to **01**. The sound you just chose is now the seed. Turning K1 again explores its children.
4. To compare, hold **SEL** here for at least 650 ms and release. This restores the previous state, including the old Grow value. Tap SEL to plant it again. Plant at zero leaves the seed alone.

Plant changes the working sound. **SAVE** is a separate step. You get one undo for Plant or Reseed, so use it before saving, loading or switching sounds.

| HOME and Grow | What you hear |
| --- | --- |
| K1 · Grow | 0–100% from seed to the selected variation |
| K2 · Mutate | 2–45% variation range. Try lower values for close relatives. |
| K3 · Space | Effect amount from 0–100% |
| K4 · Voices | One to six voices. Try one with glide for a sliding lead. |
| SELECT | Inspect groups on HOME or set glide on Grow |
| ALGORITHM | Choose a branch. Turning it from HOME also opens Grow. |
| PLAY while stopped | Tap to switch between Keys and Bulb. Hold at least 650 ms to generate a fresh set of branches. |
| OCT− / OCT+ | Shift down or up, up to three octaves each way |

**Bulb audition.** Raise Grow above zero, then switch to **BULB**. Successive keys choose successive branches as well as changing pitch. The branch cycle repeats every twelve keys. Return to **KEYS** to play the chosen branch across the keyboard.

## Keep one detail fixed

![Oscillators group with Wave B locked and SEL UNLOCK visible](guide/genes.png) ![Save destination U04 marked Empty](guide/save.png)

<details>
<summary>View both LCDs at 2×</summary>

<img src="guide/genes.png" width="480" alt="Oscillators group with Wave B locked and SEL UNLOCK visible">

<img src="guide/save.png" width="480" alt="Save destination U04 marked Empty">

</details>

1. Tap **EDIT** to enter Genes. Turn **ALGORITHM** to **OSCILLATORS**. Each of the 12 groups exposes four of the 48 genes.
2. Turn **SELECT** to **Wave B**. Tap **SEL** to lock it. The prompt now says **UNLOCK**, the action available on the next tap.
3. Tap **EDIT** again to return to Grow and try another branch. A locked gene keeps its own value through mutation and planting. You can still edit it deliberately with its knob.

**ENV**, **LFO** and **FX** jump to related groups. Tap the same button again or turn **ALGORITHM** to move through its groups. **EDIT** opens the full editor.

## Save and recall

1. Stop playback and REC, disarm held-key ARP, release the keys and let the sound decay.
2. Press **SAVE**. Use **SELECT** or **PRESETS** to choose an **Empty** destination in **U01–U28**. The example uses U04. **GLO** cancels.
3. Press **SAVE** to write. On an occupied slot, **Save again** gives you 1.8 seconds to confirm with another SAVE. Only confirm if you intend to replace that slot.
4. Look for **Saved**. If you see **Release**, let the voices and effect tail finish before retrying. **Bank only** means the bank write succeeded but startup recall is unavailable. **No bank** or **Save failed** means the sound was not saved.
5. To check the result, go to **GLO → USER**, select your slot, release any preview and tap **SEL**. Check the slot and play the patch.

**On the FM‑1**, a successful bank save writes the sound to device storage. **In the browser**, the bank lives in memory until the page is closed or reloaded. Neither version saves the sequencer pattern with a seed.

## Browser shortcuts

| Action | Browser control |
| --- | --- |
| Start audio | Click a piano key or a phrase example |
| Play chromatically from F3 | `A W S E D R F G Y H U J K I L O ; P` at octave zero |
| Change preset | Left and right arrows |
| Adjust a knob | Click − or +, use the wheel, or drag its label vertically. Shift multiplies button or wheel steps by five. |
| Return to HOME | Escape |
| Clear stuck notes | PANIC stops playback and releases notes |

Next, [write a 32-step call and response](PHRASES.md#call-and-response) or [play a held chord through Pin Rush](PHRASES.md#held-key-arp).
