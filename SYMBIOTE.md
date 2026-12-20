# GENO-1 · Symbiote

Symbiote adds a living Grow display to GENO-1 v19. The prior GitHub release and hosted GitHub player are v19. The [v20 release](https://github.com/cybrcafe/geno-1/releases/tag/v20) contains the same firmware and complete source archive as [itch.io](https://cyber-cafe.itch.io/geno-1). The original internal module label is 18.

## Try it

Extract the [source ZIP](https://github.com/cybrcafe/geno-1/releases/download/v20/GENO-1-Symbiote-Source.zip) and open **GENO-1-Symbiote.html** in Chromium. Enable audio and press **SEL**. The initial F01 patch opens with 0% Grow and 23% Mutate. Hold A, D and G for a chord. Raise **K1** through 50% to 100%. Raise **K2** to 45%, then return it to 23%. The paths are repeatable. Tab to a knob and use arrows, or click the knob and use the panel's plus and minus buttons. Shift changes five detents at once.

Tap **SEL** in Grow. The current sound becomes the seed immediately. Grow reads 0%, the branch reads 01 and the on-screen creature contracts and settles. Raising K1 starts new growth. Holding SEL for at least 650 ms before releasing undoes the last Plant. Saves in the browser last only until reload.

## Three depths on one LCD

1. The rear Cycles pass contains the transparent bell with a scalloped membrane, supporting ribs and twelve jointed fangs.
2. The display code draws twelve colored paths with staggered forks at the current Grow and Mutate settings. Increasing Grow advances the tips toward the glass. Increasing Mutate bends the stems and lengthens additional branches. Neither elapsed time nor a random number stream affects the resting shape. The coverage test clips each antialiased pixel to radius 60.5 around the vessel center between pixels.
3. The second Cycles pass puts the seed and four independently emerging, folded cortex lobes over the roots. The original ports and the active branch draw last.

The same 17 growth poses and four settling poses drive both passes. The screen blends adjacent layers with the original 32-step weights. The existing Plant clock draws in over 360 ms and settles over the following 270 ms. Audio commits at the start. The instrument controls, synthesis, save format, boot sequence, other screen artwork and separate DNA animation are unchanged.

## Editable source

The supplied project script creates the original scene in Blender 5.3.1. The build uses the included native sprite renders. The Blender timeline carries both sprite passes. The live veins are in modules/geno1/symbiote.h and appear in the instrument preview. In Blender, scrub frames 1–17 for growth and 18–21 for the settle. Cycles is configured for a 240 × 240 orthographic transparent render.

The native straight-alpha renders in art/growth are the build inputs. To regenerate the original geometry separately, copy art/create_growth.py into an empty working folder, create a growth subfolder there, and run Blender 5.3.1 in background mode with that Python file. The script creates a scene and writes renders beside itself. Keep this separate from hand edits. For privacy, the distributed PNGs omit the original render paths. All RGBA samples remain unchanged. For an edited scene render the two collections of objects separately, retaining framing and frame numbers. Index 00 is Blender frame 1.

Run `(cd art && python3 pack.py)` after replacing passes. The color tables include actual coverage from the semi-transparent material. Both passes reuse two 120-byte row buffers. The other art palettes remain fixed. See BUILDING.md for the verified build. The pinned output hashes apply to this specific art.

## Verification

The application occupies 480,256 of 581,564 bytes. Static module data and BSS occupy 275,912 of 278,528 bytes. The image remains on the existing FM-1_94801 host with its original updater and BLE module. Identify this build by its full digest in BUILDING.md.

The six stable 240 × 240 RGB565 comparisons between the Chromium panel and the exact packaged B36014 emulator capture had zero pixel mismatches. The intermediate Plant captures are from separate render clocks. The firmware guide example also returned from 54% on branch 06 through Plant to zero on 01, then back to 54% on 06 with Undo. Only the temporary UNDONE message differed from the original screen.

Every combination of 101 Grow detents and 44 Mutate detents was checked for bounds, deterministic redraw and a covered center. The vein-only footprint grew from 1,599 to 3,796 pixels across the Mutate range at full growth. The host test also checked all 100 nonzero starting values for Plant. The reference audio and transport hashes passed unchanged. The 100-preset stress test ran 307,200 audio blocks with zero clips. The B36014 emulator reported zero starved audio halves with a six-note chord, maximum Mutate, growth and replanting.

The exact 12.2-second knob sweep used 53% LCD wire time on the candidate and 54% on v19. Both runs raised the emulator's high LCD utilization warning. The full LCD capture includes progressive transfers. The packaged update was installed on one B36014 FM-1 running GENO-1. The instrument restarted and the owner confirmed operation. No claim of testing other boards or interrupted updates is made.
