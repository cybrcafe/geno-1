# GENO-1 · five-digit product identity

**FM-1_94801** is the application identity for v18-pre2. It appears in both the firmware package and the USB MIDI identity reply. USB hardware vendor and product descriptors are unchanged. This is an experimental build for manual testing on FM-1 only.

| Item | Observed value |
| --- | --- |
| Filename | GENO-1-v18-pre2.fwsc |
| Size | 611,118 bytes |
| SHA-256 | `8a7c3a8b5eec13e14d21ab8fa14f3d366920e4f5f15f1ee75b60e13c3fde86fd` |
| Application | FM-1_94801 |
| Updater when already in the bundled loader | ota-FM-1_900 |
| Recovery boot | FM-1_000 |
| Previous v18-pre1 | FM-1_949 |
| Host | 0.9, 999d5fa+, ABI 2 |
| Instrument | GENO-1 module 18 |
| Test target | FM-1, UC25HQ80, JEDEC 0xB36014 |

![About page in the emulator](about.png)

## Availability

On 2026-12-20 the [Firmware Hub checker](https://thefirmwarehub.com/submit/#check) returned “Free ✓ No firmware on the hub uses it.” for the full string `FM-1_94801`. A separate comparison used the 00:29 UTC catalogue snapshot, with 522 listings and 7 reserved entries. There were no exact product matches or specific identity-family matches. Twenty-two generic patterns match any FM-1 number of three through eight digits. They do not allocate that whole namespace to their owners. The checker distinguishes these from a competing family. This is an availability check, with no reservation, listing or guarantee against unlisted projects.

Firmware list data from [The Firmware Hub](https://thefirmwarehub.com), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), adapted to count matches.

## Why the loader can keep its existing identity

The [platform customization guide](https://github.com/joakimeriksson/fm1-dock/blob/999d5fa1482644dd336a53b0327edabd1b63f027/docs/MAKE-IT-YOURS.md#3-your-package-identity) names PRODUCT as the project setting. We used that setting in a separate checkout and built the same standalone configuration. The [only platform change](identity.patch) sets this one string and documents it. The optional command-line identity parameter still has its original three-digit limit.

- The [builder](../dock/tools/build.py) supplies the project ID to the application and packager. The [running application](../dock/firmware/src/platform.c) reports it through [USB MIDI](../dock/firmware/src/ota.c).
- The [update loader](../dock/firmware/loader/loader.c) is compiled separately and defines its own identity. Its exact binary matches pre1, SHA-256 `d021b4ee321a3aec745d179264ef06c784f872595e1672a370e63e1132af6161`.
- The [official CLI](https://github.com/joakimeriksson/fm1-dock/blob/999d5fa1482644dd336a53b0327edabd1b63f027/tools/fm1_install.py) and [web installer](https://github.com/joakimeriksson/fm1-dock/blob/999d5fa1482644dd336a53b0327edabd1b63f027/docs/install/fm1install.js) accept numeric application suffixes. They apply their separate three-digit recognition rule to interrupted loader sessions. The bundled loader satisfies it unchanged. A fictional `ota-FM-1_94801` was refused in both test suites as expected.

## What was exercised

1. A clean rebuild reproduced the exact package. The GENO-1 and Bluetooth module images and update loader matched v18-pre1 byte for byte. Host size increased by four bytes. Packed application size remained 431,104 bytes.
2. [57 fm1-live runs](identity-results.json) used this exact package, UC25HQ80 and the 240 MHz emulator setting. The real emulated USB app handshake returned `FM-1_94801` after clean boot, upgrade, reboot, post-install boot, interrupted-install recovery and while playing. Rescue returned `FM-1_000`. All 44 available raw audio captures matched pre1. 56 LCD images matched, with About showing the new build stamp. No observed event losses or audio overruns. The maximum observed render cost was 59,488 ticks.
3. The [unmodified official web installer](installer-web.txt) ran against its upstream simulated WebMIDI device with the actual package. Package and product checks, normal installation, resume, rescue, return to pre1, cancellation, wrong board, foreign loader, tampered file and incorrect final ID were tested.
4. The [unmodified official CLI](installer-cli.txt) ran with its virtual backend interface. The test supplied application handshakes and list responses captured from the emulator. It simulated the documented loader port. It compared every returned image byte, interrupted transfer after 355 data requests and restarted the normal CLI on the same package. The 611,098-byte logical image was delivered in full. Error messages in these logs are expected negative controls.
5. The [upstream C loader harness](loader-tests.txt) applied the exact package to a simulated stock V15 image. Interruptions at five write positions converged to the same final flash. Direct reboots preserved that image. A separate pre1 upgrade, reboot and simulated return to pre1 preserved the synthetic bank region and the first 16 KiB. The return handshake was `FM-1_949`.

**Limits.** The installer transport fixtures, loader harness and CPU emulator are separate tests. They do not exercise uninterrupted physical USB re-enumeration, an actual power cut, the stock V15 first-stage handoff, stock restoration, radio performance or a live Firmware Hub installation. Verify those before treating this as a hardware-qualified release. No installer, update handler, loader, device check or integrity check was changed.
