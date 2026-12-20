# Reproduce v20 · Symbiote

The v18 and v18-pre2 builds remain at their original tags. This revision retains the module version, product ID and save formats. The unmodified v19 SHA-256 starts with 65be9f12. The Symbiote package has SHA-256 `8fe1484972f6ff585fbcf5bb260f9836ae51d2f47ebd0f2be98cccb94ff6fadd`. The itch.io download uses the identical firmware under the name GENO-1-Symbiote.fwsc. The build script retains the original internal output name.

Build on Linux x86-64 from the repository root. Use Git, Bash, Python 3.12, NumPy 2.3.5, Pillow 13.0.0, GCC 14.2 and Clang/wasm-ld 19.1.7. The browser build is independent of the device SDK.

## Browser and tests

For the full Symbiote browser checks below, extract the [matching source ZIP](https://github.com/cybrcafe/geno-1/releases/download/v20/GENO-1-Symbiote-Source.zip) and run them in its root. This Git tag preserves the existing v19 public player in the root HTML and docs/try. The device build inputs in the tag and source download are identical. Run the standalone firmware instructions below directly from either tree.

```sh
bash web/preview.sh
python3 docs/try/extract.py
python3 docs/try/check.py
python3 web/offline.py
python3 web/check_growth.py . ../growth-test --motion --require-veins
python3 web/check_growth.py . ../offline-test --offline out/GENO-1-Symbiote.html --require-veins
bash check.sh
python3 web/check.py
node web/test_part_sounds.js
python3 web/check_part_sounds.py
```

Open `index.html` directly. The UI test uses Playwright 1.62 and Chromium. Set CHROMIUM to its executable if needed. The native test checks audio hashes against the recorded Linux reference. Other compilers and architectures may round differently.

Run `bash regenerate.sh` to rebuild the factory catalogue, Spleen subset, Cyber Café microprint, RGB565 sprite tables and browser file. The editable inputs for the screen are 90 native RGBA layers and the associated maps. The source in `art/orbit.txt` defines the original coverage grid. `art/orbit.py` varies interior glyphs without changing exposed edges. The remaining original C tables and Inter bitmap data are compiled directly.

## Standalone FM-1 firmware

Use an unmodified [fm1-dock checkout](https://github.com/joakimeriksson/fm1-dock/tree/999d5fa1482644dd336a53b0327edabd1b63f027) and its documented [JieLi build tools](https://github.com/joakimeriksson/fm1-dock/blob/999d5fa1482644dd336a53b0327edabd1b63f027/tools/get_toolchain.sh). The tested Linux toolchain is jieli-linux-toolchains-20260730.1. Install the [AC79 SDK](https://gitee.com/Jieli-Tech/fw-AC79_AIoT_SDK) at tag AC79NN_SDK_V1.2.1_2023-12-13. Its three required build inputs are validated against `dock/tools/build.py`. The external compiler and SDK are not bundled.

```sh
export JIELI_TOOLCHAIN=/absolute/path/jieli-linux-toolchains-20260730.1
export AC79_SDK=/absolute/path/fw-AC79_AIoT_SDK
python3 build.py --release
sha256sum out/GENO-1-v19-Symbiote-private.fwsc
```

The script obtains a temporary Git checkout for the pinned host revision used by the build stamp. Set DOCK_REPO to a local Git clone of fm1-dock for offline use. It applies the [two-line product setting](docs/identity.patch) and compares all included platform files with the resulting tree, adds GENO-1 to the checkout, builds GENO-1 first with BLE, and checks the output against the Symbiote package digest above. The [identity report](docs/identity.md) documents the FM-1_94801 candidate. The command never accesses an instrument. Plain `python3 build.py` produces an emulator image for the same product and skips packaging.

## Emulator entry point

Use [fm1-emu](https://github.com/joakimeriksson/fm1-emu) 0.6.0. After building the release, set FM1_LIVE to the absolute path of fm1-live. From the repository root use an isolated directory and a fresh simulated flash.

```sh
fw="$PWD/out/GENO-1-v19-Symbiote-private.fwsc"
mkdir -p out
run=$(mktemp -d "$PWD/out/run.XXXXXX")
(
  cd "$run"
  mkdir work
  FM1_STRICT=1 FM1_BENCH_KEYS='' "$FM1_LIVE" --fwsc "$fw" --flash-chip uc25hq80 --mhz 240 --shot 3184 --flash "$run/flash.bin" --lcd-only
)
```

Inspect `work/lcd.ppm` under that run directory. Set FM1_BENCH_KEYS to `1190:21,1270:25,1350:28,1440:32,1540:35,1640:37` for a simulated chord. Without an explicit empty key script, the emulator can play built-in test notes. The physical flash and update process are outside this test.

## Platform and rights

The host platform under `dock/` is the subset used for this target. Only the application product setting in tools/build.py and its comment differ from upstream. The normal command-line identity option retains its three-digit rule. It includes the loader, board support, USB, BLE, fallback sine, ABI, builder and licenses. The source of the actual instrument is `modules/geno1/`. The upstream attribution table also describes other instruments which are not included. Keep [the license bundle](NOTICES.txt), [source](README.md) and build instructions with redistributions. See [upstream licensing](dock/LICENSING.md) for the Apache-2.0 SDK inputs and hardware dependencies. This software carries no warranty.
