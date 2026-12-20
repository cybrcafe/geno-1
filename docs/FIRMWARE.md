# GENO-1 Symbiote · Install and recover

Experimental full firmware for the M-VAVE FM-1 only. A firmware change may erase data or leave the instrument in update mode. If you cannot confirm your device or recovery options, play the browser version instead. Independent software, provided without warranty.

On 20 December 2026, this exact package was installed over GENO-1 on one FM-1 with flash ID B36014. The installer reported 100%, the device restarted and the owner confirmed operation. Other chips, migration directly from stock, interruption recovery and restoration to stock were not tested with Symbiote.

File   GENO-1-Symbiote.fwsc
Bytes  611118
SHA-256  8fe1484972f6ff585fbcf5bb260f9836ae51d2f47ebd0f2be98cccb94ff6fadd

Verify with Get-FileHash .\GENO-1-Symbiote.fwsc -Algorithm SHA256 in PowerShell, shasum -a 256 GENO-1-Symbiote.fwsc on macOS, or sha256sum GENO-1-Symbiote.fwsc on Linux. Stop if any digit differs.

## Before installing

1. Verify compatibility with the exact model, current firmware, flash chip and updater. Use a supported backup tool and export wanted patches and projects separately. Confirm you have a working restore option before proceeding.
2. Connect one FM-1 using stable power and a reliable USB data cable. Close other MIDI programs and keep the computer awake.
3. Use the official upstream fm1-dock installer from the full upstream checkout. The source download includes the build subset. Get the installer here:

https://github.com/joakimeriksson/fm1-dock/tree/999d5fa1482644dd336a53b0327edabd1b63f027

In a Python 3 environment at that checkout's root, place the verified .fwsc beside the tools directory and run the following, using python instead of python3 on Windows if appropriate.

    python3 -m pip install mido python-rtmidi
    python3 tools/fm1_install.py --info

Check that the correct instrument is running and that no previous update is pending. If the device or support is uncertain, stop. The next command requests confirmation before a normal install.

    python3 tools/fm1_install.py GENO-1-Symbiote.fwsc

4. Confirm only after checking both the file and the device. Respect any refusal. Keep the instrument connected through writing, automatic restart and the installer's final check.
5. Check HOME on the LCD. Start at low volume and play a key. Press SEL, raise K1, and turn K2 to see the new branches. Other versions share FM-1_94801 and may show the same internal v18 module label. The package hash identifies the exact build.

## If something goes wrong

- During a write, keep power and USB connected. Do not try a second installer or rescue keys.
- If a transfer was interrupted, follow the original installer's recovery instructions with the same verified package. Stop on a conflicting loader, identity or refusal. Do not force a write.
- With no update active, the included host documents holding OCT+ from before power-on for a safe sine-only start or OCT- for silent USB rescue. The host must be able to boot. Rescue does not return the unit to stock.
- Confirm compatibility with M-VAVE's FM1 Workbench before using its original V15 return option. Use only a restore package for your exact unit. If the tool cannot identify the device, stop and consult the vendor. Check the stock interface and version before restoring compatible data.

Official Workbench    https://open.m-vave.com/fm1-workbench
Community rescue      https://thefirmwarehub.com/tools/rescue/
Previous v19 release  https://github.com/cybrcafe/geno-1/releases/tag/v19

## Source and licenses

Get GENO-1-Symbiote-Source.zip free from this same itch.io page. It contains the complete corresponding source, build instructions, the matching offline instrument and third-party notices. GENO-1 is GPL-3.0-only with separate terms for included components. See LICENSE and NOTICES.txt.
