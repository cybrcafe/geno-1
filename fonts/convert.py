# SPDX-License-Identifier: BSD-2-Clause
"""Offline. Emit a 44-character column-major C header for the instrument."""
from pathlib import Path
import hashlib,re
root=Path(__file__).resolve().parent
def source(f,oid):
 data=(root/f).read_bytes()
 assert hashlib.sha1(b"blob %d\0"%len(data)+data).hexdigest()==oid,f
 return data.decode()
bdf=source("spleen-5x8.bdf","4bb2746d0d801cf2065ed5f3ca90f45032e1819b")
lic=source("LICENSE","6928cd0fc323641bac9f0abc1268ed063d782edb")
chars="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ%-/<>+.#"
header="/* SPDX-License-Identifier: BSD-2-Clause\n * Spleen 5x8 2.3.0. GENO-1 subset, packed into seven rows.\n * Source https://github.com/fcambus/spleen\n * "+"\n * ".join(lic.rstrip().splitlines())+"\n */\nstatic const uint8_t glyphs[][5]={\n"
seen=set()
for c in chars:
 part=bdf.split("\nENCODING "+str(ord(c))+"\n",1)[1].split("ENDCHAR",1)[0]
 assert "BBX 5 8 0 -1" in part
 row=bytes.fromhex(part.split("BITMAP\n")[1])
 assert len(row)==8
 # 42 glyphs have a blank ascender. Shorten one repeated outside
 # pixel for percent and slash, keeping the full diagonal direction.
 assert not row[0] or c in '%/'
 row=row[1:]
 cols=bytes(sum(((r>>(7-x))&1)<<y for y,r in enumerate(row)) for x in range(5))
 assert any(cols) and cols not in seen and max(cols)<128,c
 seen.add(cols)
 header+=" {"+",".join("0x%02x"%v for v in cols)+"}, /* "+c+" */\n"
header+="};\n"
assert len(seen)==44
(root.parent/"modules/geno1/pixeltype.h").write_text(header)
print("Verified both source blobs and 44 distinct glyphs, 220 bytes in firmware")
