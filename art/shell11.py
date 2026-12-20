# SPDX-License-Identifier: GPL-3.0-only
"""Lossless RGB565 faceplate coding for an existing quantized 240px shell."""
from collections import Counter
import numpy as np

def emit(f, pix, palette):
    # Collapse equivalent quantizer entries only after packing to the LCD format.
    assert pix.shape == (240, 240) and len(palette) == 64
    rgb = np.asarray(palette, dtype=np.uint16)[pix]
    colors, inv = np.unique(rgb, return_inverse=True)
    if len(colors) > 32:
        raise ValueError("The shell requires more than 32 distinct LCD colors")
    row = inv.astype(np.uint16).reshape(-1, 3)
    words = (row[:, 0] | row[:, 1] << 5 | row[:, 2] << 10).tolist()
    # Dict iteration is deterministic even if two triplets have the same count.
    lookup = {key:i for i,(key,_) in enumerate(Counter(words).most_common(255))}
    triples = [int(colors[(key >> shift) & 31])
               for key in lookup for shift in (0, 5, 10)]
    packed = bytearray()
    for key in words:
        tag = lookup.get(key)
        if tag is None:
            packed.extend((255, key & 255, key >> 8))
        else:
            packed.append(tag)
    def emit_table(ctype, name, data):
        print('static const', ctype, name + '[]={', file=f)
        for off in range(0, len(data), 72):
            print(','.join(map(str, data[off:off+72])) + ',', file=f)
        print('};', file=f)
    emit_table('uint16_t', 'plate_rgb', colors)
    emit_table('uint16_t', 'plate_tri', triples)
    emit_table('uint8_t', 'plate_code', packed)
    return len(packed) + 2 * (len(colors) + len(triples))

