# Spleen on the GENO-1 panel

[Spleen](https://github.com/fcambus/spleen) 5×8 version 2.3.0 is by Frédéric Cambus and distributed under BSD-2-Clause. Keep the [notice](LICENSE) with source and binary distributions. The browser preview includes it under Credits and licenses.

Run `python3 fonts/convert.py` from the repository root. It checks the upstream Git object IDs of the BDF and license before generating `modules/geno1/pixeltype.h`.

The 44 glyphs fit the existing 5×7 masks, six-pixel advance and 220-byte table. The top BDF row is blank on 42 characters. The slash and percent lose their topmost pixel. The separate three-by-four microprint in the opening emblem is original project artwork.
