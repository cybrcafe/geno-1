# GENO-1 on the Skiff panel

[Play online](https://cybrcafe.github.io/geno-1/try/) · [Classic player](https://cybrcafe.github.io/geno-1/try/classic.html) · [Playing guide](../PLAYING.md) · [Phrases and ARP](../PHRASES.md)

This folder contains the browser panel and its editable source. It uses the original GENO-1 v18-pre2 browser module. The FM‑1 drawing comes from [Skiff](https://github.com/illuminus5/skiff/tree/8df2d05dd7ded400a22a272ad514db3619814a8b/web). No hardware, external assets or MIDI permissions are needed. Reloading clears browser saves.

## Run locally

From the repository root, serve the docs directory on loopback with `python3 -m http.server 8000 --bind 127.0.0.1 --directory docs`. Open <http://127.0.0.1:8000/try/>. GitHub Pages serves this same directory under the project prefix. For the original offline experience, open `classic.html` directly.

Start with your device volume low. Play A, D and G together or press **Enable audio**. Turn knobs by dragging vertically, scrolling or selecting one and using the − and + buttons. **Larger LCD** uses the side layout. The portrait layout gives the LCD more room on small screens. The browser’s MASTER knob controls output volume. The GENO-1 keys, panel buttons, encoders and indicators correspond to the same browser module as the classic panel.

## Source and verification

- [panel.js](panel.js) contains the unchanged Skiff SVG geometry. [player.js](player.js) maps the controls by name and reads the GENO-1 display and LED exports. [try.css](try.css) and [index.html](index.html) style and arrange the instrument.
- [output.js](output.js) sends stereo audio to Web Audio using a small pool of 256-frame blocks at 44.1 kHz. If AudioWorklet is unavailable the browser uses the original ScriptProcessor API where supported. The synth and display continue to share one WASM instance.
- [extract.py](extract.py) rebuilds the generated files from the pinned repository-root `index.html` and `NOTICES.txt`. Run `python3 docs/try/extract.py` from the root. Follow the [v18-pre2 source build](https://github.com/cybrcafe/geno-1/blob/v18-pre2/BUILDING.md) for the underlying software. The extractor checks the original HTML and WASM hashes before copying.
- [check.py](check.py) uses Python 3, Playwright and Chromium. Install the Python Playwright package and its Chromium browser or set `CHROMIUM` to your Chromium executable. Run `python3 docs/try/check.py`. It starts a temporary loopback server at the Pages path and exercises the controls without accessing a hardware device.
- The unchanged WASM module is 359,297 bytes. Its SHA-256 is `f8199bbfda770e5796ee7bf1350fd1cd44763dce93af5123d82acff78860245e`.

This panel runs the browser instrument. It does not emulate firmware installation, nonvolatile storage or physical USB and BLE connections.

[Credits and source pins](CREDITS.txt) · [GPL-3.0-only](GPL-3.0.txt) · [DotGothic16 font license](OFL.txt) · [Original GENO-1 notices](NOTICES.txt)
