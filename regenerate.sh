#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")"
python3 catalogue.py
python3 fonts/convert.py
python3 art/orbit.py
(cd art && python3 pack.py)
bash web/preview.sh
