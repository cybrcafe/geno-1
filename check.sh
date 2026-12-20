#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p out
m=modules/geno1
cc=(gcc -std=c11 -I"$m" -Idock/firmware/dock -Wall -Wextra -Werror -Wno-missing-field-initializers -DPORTABLE -O2 -ffp-contract=off)
san=(-fsanitize=undefined,float-cast-overflow,bounds -fno-sanitize-recover=all)
core=("$m"/{dsp,genome,rhythm}.c)
run_test() {
    local name=$1
    shift
    "${cc[@]}" "${san[@]}" "web/$name.c" "$@" -o "out/$name"
    "out/$name"
}
run_test test_symbiote -DDRIFT_BANK -ffunction-sections -fdata-sections -Wl,--gc-sections
run_test test_wake17 -DDRIFT_BANK -ffunction-sections -fdata-sections -Wl,--gc-sections "$m/screen.c"
run_test test_host12 -DDRIFT_BANK "$m"/{mapping,screen}.c "${core[@]}"
run_test test_arp12 "$m/rhythm.c"
run_test test_rhythm11 "$m/rhythm.c"
run_test test_rhythm11 -DDRIFT_BANK -DTEST_DSP "${core[@]}"
run_test test15
run_test clock16
run_test stress15 -DDRIFT_BANK "${core[@]}"
check_audio() {
    local name=$1 expected=$2
    "${cc[@]}" -DDRIFT_BANK "web/$name.c" "${core[@]}" -o "out/$name"
    "out/$name" | sha256sum | tee "out/$name.sha256"
    grep -q "^$expected " "out/$name.sha256"
}
check_audio test_sounds c17af568b87de01fa1fc83ea498b52a0aed2809a7fc086e0ab66388fdf073ec7
check_audio compare_transport 3285f537208f1164d1c6ee465924d4b5375e92498cfbef93d191dadadbf9c6ff
echo "PASS reference sound and transport streams"
