#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")"
m=../modules/geno1
mkdir -p includes ../out
printf 'typedef __INT8_TYPE__ int8_t; typedef __INT16_TYPE__ int16_t; typedef __UINT32_TYPE__ uint32_t; typedef __UINT16_TYPE__ uint16_t; typedef __UINT8_TYPE__ uint8_t; typedef __INT32_TYPE__ int32_t;\n' > includes/stdint.h
"${CLANG:-clang}" --target=wasm32 -nostdlib -ffreestanding -fno-builtin -O3 -ffp-contract=off -DPORTABLE -DDRIFT_BANK -Iincludes -I$m -I../dock/firmware/dock $m/{genome,dsp,screen,mapping,rhythm}.c preview.c \
 -Wl,--no-entry,--export-memory,--initial-memory=1048576,--max-memory=1048576,--export=boot,--export=ev,--export=paint,--export=samples,--export=check,--export=example,--export=led,--export=panic -o geno18.wasm
python3 - <<'PY'
from pathlib import Path
import base64,html
src=Path("preview.html").read_text().replace("WASMBYTES",base64.b64encode(Path("geno18.wasm").read_bytes()).decode())
licenses=html.escape(Path("../NOTICES.txt").read_text())
assert src.count('</main>')==1
src=src.replace('</main>', '<details style="margin:14px auto;color:#bfc5b7;font-size:12px"><summary style="cursor:pointer">Credits and licenses</summary><pre style="white-space:pre-wrap;overflow-wrap:anywhere">'+licenses+'</pre></details></main>')
Path("../index.html").write_text(src)
PY
