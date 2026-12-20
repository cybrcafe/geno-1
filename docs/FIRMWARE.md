[GENO-1](../README.md) / FM‑1 firmware · [Playing](PLAYING.md) · [Phrases and ARP](PHRASES.md)

# Before installing v19

> [!WARNING]
> This is an experimental, standalone firmware for the **M‑VAVE FM‑1 only**. Writing firmware can erase sounds or leave a device in update mode. Cyber Café tested v18 on a physical FM-1. The B36014 stock install and return used v18-pre2. A real interrupted-write recovery was not tested. If you depend on the instrument or cannot verify recovery, [try the offline instrument](https://cybrcafe.github.io/geno-1/try/) and keep your current firmware.

The full package boots into GENO-1. You do not need to install fm1-dock first. It includes a Dock-derived host and loader. The instrument’s hardware bootloader is outside this project.

## Get the matching files

Use the [v19 release](https://github.com/cybrcafe/geno-1/releases/tag/v19). The old v18-pre1 reports `FM-1_949`. This build reports `FM-1_94801`. An identity reply alone cannot verify a build or select a safe restore package.

| Download | Use |
| --- | --- |
| [GENO-1-v19.fwsc](https://github.com/cybrcafe/geno-1/releases/download/v19/GENO-1-v19.fwsc) | Full FM‑1 package, 611,118 bytes |
| [GENO-1-v19-source.zip](https://github.com/cybrcafe/geno-1/releases/download/v19/GENO-1-v19-source.zip) | Corresponding release source, offline browser instrument and build instructions |
| [GENO-1-v19.sha256](https://github.com/cybrcafe/geno-1/releases/download/v19/GENO-1-v19.sha256) | Compare the entry for the exact file you downloaded |
| [NOTICES.txt](https://github.com/cybrcafe/geno-1/releases/download/v19/NOTICES.txt) | Credits and license terms |

**Firmware SHA-256**

```text
65be9f12a5069053aeefd3fc896ce564eba1eeda81281c1287a56658066c62e5
```

Run the command for your system in the folder containing the download. Compare all 64 hexadecimal digits.

| System | Command |
| --- | --- |
| Windows PowerShell | `Get-FileHash .\GENO-1-v19.fwsc -Algorithm SHA256` |
| macOS | `shasum -a 256 GENO-1-v19.fwsc` |
| Linux | `sha256sum GENO-1-v19.fwsc` |

## Decide whether to proceed

- Confirm the exact instrument, current firmware, flash chip and supported migration path. The emulator target was **UC25HQ80, JEDEC 0xB36014**. A matching number is only one check. Other chips and related keyboards are outside the evidence here.
- Back up the device with a tool that supports your current firmware. Export wanted projects, sounds and samples separately where applicable. Confirm you can read the backup and have an original FM‑1 V15 restore route. Switching firmware does not guarantee data formats carry over.
- Read the [release limits](../RELEASE.md), [upstream installation guidance](https://github.com/joakimeriksson/fm1-dock/tree/999d5fa1482644dd336a53b0327edabd1b63f027) and [stock return section](#return-to-stock-v15) first. Stop if any required support is unclear or the firmware hash differs.
- Use stable power, a reliable direct USB data connection and one FM‑1. Close DAWs, web MIDI tabs and other MIDI clients. Keep the host computer awake and the connection intact during the transfer.

## Manual installation route

For v18-pre2 the project tested the [upstream command-line installer](https://github.com/joakimeriksson/fm1-dock/blob/999d5fa1482644dd336a53b0327edabd1b63f027/tools/fm1_install.py) against a virtual device. The installation steps below are for experienced owners who have independently confirmed their hardware and recovery path.

1. Get the [full upstream checkout at 999d5fa](https://github.com/joakimeriksson/fm1-dock/tree/999d5fa1482644dd336a53b0327edabd1b63f027). GENO-1’s `dock/` folder contains the build subset. Run the following from the root of the upstream checkout with Python 3 and a suitable Python environment.

   ```sh
   python3 -m pip install mido python-rtmidi
   python3 tools/fm1_install.py --info
   ```

2. Check the detected instrument and state. If an earlier update is still active, follow its own recovery instructions first. For a normal install, place the verified file in that checkout’s root. The next command starts the installer and asks for confirmation before a normal write.

   ```sh
   python3 tools/fm1_install.py GENO-1-v19.fwsc
   ```

3. Review the model and file. Cancel on any discrepancy. Respect refusals, including a wrong model, incompatible loader or add-on overlap. Keep the instrument connected through transfer, reboot and the installer’s final check.
4. Confirm GENO-1 HOME and the application reply `FM-1_94801`. Play a note at low volume, turn PRESETS and try a spare **empty** user slot if you need to test recall. Do not overwrite an existing patch to test the installation.

![Dock About with GENO-1 v18 on the simulated B36014](guide/about.png)

<details>
<summary>View the LCD at 2×</summary>

<img src="guide/about.png" width="480" alt="Dock About with GENO-1 v18 on the simulated B36014">

</details>

**Emulated About page, 240 × 240.** On hardware, hold **HOME** alone for 1.5 seconds to open the host picker. Scroll with SELECT to **OPTIONS → ABOUT** and tap **SEL**. Look for host **0.9 (999d5fa+)** and **GENO-1**. The embedded version label may still read v18 on v19. On v19, the SEQ screen has the **SEQ+PRESETS SOUND** hint. HOME backs out. Host and module version numbers are shared with earlier builds. Keep the package hash with your records.

## If startup or an update fails

| Situation | What to do |
| --- | --- |
| The installer is writing | Maintain power and the USB connection. Do not test rescue keys or attempt a second update. |
| A previous transfer was interrupted | Identify the updater and package that began it. The bundled loader reports `ota-FM-1_900`. Follow that installer’s resume instructions with the same verified package. Stop on any conflicting identity or refusal. |
| A completed installation boots into trouble | With no write active, the Dock host documents **OCT+** held from before power-on until the screen lights for a safe sine-only start with radio off. |
| Normal startup is unavailable | If this host is still reachable, **OCT−** held from before power-on until the screen lights requests USB rescue. The simulated reply was `FM-1_000`. This mode provides the updater and is silent. It does not reinstall stock firmware. |

These key combinations depend on the host starting successfully. If the updater cannot identify the device, stop and use the vendor’s supported recovery guidance. The [Firmware Hub rescue page](https://thefirmwarehub.com/tools/rescue/) is a separate community resource.

## Return to stock V15

M‑VAVE documents an original V15 return option in its [FM1 Workbench](https://open.m-vave.com/fm1-workbench). Its [compatibility notes](https://github.com/m-vave/fm1_open/blob/1c93fc6b3cf8a121b0cd1f96c117583972779087/README.md#L28-L34) limit migration support to compatible third-party firmware. A full GENO-1 v18-pre2 → stock V15 round trip on B36014 hardware passed, using the Firmware Hub restore tool for the return to stock.

1. Export what you need before changing firmware. Verify that the official tool supports your model, current firmware, device state and flash chip. If it cannot confirm compatibility, stop.
2. Use the Workbench’s original V15 return option only when supported. Check the target and follow its instructions through completion and restart. Use the package intended for your exact FM‑1.
3. Confirm the stock interface, version and normal operation before restoring compatible backup data. The stock V15 application typically reports `FM-1_015`. Verify the actual version on the instrument too.

## Test coverage

The updated v18 controls passed eight emulator scenarios. See [the v18 notes](https://github.com/cybrcafe/geno-1/releases/tag/v18). Cyber Café also tested v18 on a physical FM-1.

### Earlier v18-pre2 testing

The [identity report](identity.md) links the full evidence. These checks were separate software tests.

| Test | Observed result |
| --- | --- |
| [fm1-live](identity-results.json) | 57 scenarios at the 240 MHz emulator setting. Peak observed render cost was 59,488 ticks, with no observed lost events or render overruns. |
| Audio and display regression | All 44 captured PCM streams matched pre1. 56 of 57 LCD frames matched. About displayed the changed build stamp. |
| [CLI](installer-cli.txt) and [web](installer-web.txt) installers | Simulated MIDI transfers, resume and refusal cases |
| [Loader harness](loader-tests.txt) | Five interruption points reached the same final image on a simulated stock V15 layout. A simulated return to **pre1** preserved synthetic bank data. |

The tests did not verify physical USB reconnection, the stock handoff, a physical power cut, radio operation or stock restoration. A successful identity lookup does not imply a Firmware Hub reservation, listing or supported automatic update.

[Build instructions](../BUILDING.md) · [Project notices](../NOTICES.txt) · [Platform licenses](../dock/LICENSING.md) · [GPL-3.0-only](../LICENSE)
