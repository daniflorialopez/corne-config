#!/bin/sh
# Build the host-side simulator from keymap.c and run every case file.
#
#   tests/run.sh                    all of tests/cases/*.tsv
#   tests/run.sh --trace "t Arcane" show the text after each token
#
# Needs a C compiler. Set CC, or have cc/gcc/clang on PATH; on NixOS:
#
#   nix-shell -p gcc --run tests/run.sh
#
# This checks the keymap's logic on resolved key events. It does not exercise
# QMK's tap-hold or combo timing, the HID report, or the host -- see sim.c.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
keymap=$(dirname "$here")
qmk=${QMK_HOME:-$(cd "$keymap/../../../.." && pwd)}

if [ -z "${CC:-}" ]; then
    for candidate in cc gcc clang; do
        if command -v "$candidate" >/dev/null 2>&1; then
            CC=$candidate
            break
        fi
    done
fi
if [ -z "${CC:-}" ]; then
    echo "tests/run.sh: no C compiler found. Set CC, or: nix-shell -p gcc --run tests/run.sh" >&2
    exit 2
fi
if [ ! -f "$qmk/quantum/keycodes.h" ]; then
    echo "tests/run.sh: no QMK tree at $qmk. Set QMK_HOME." >&2
    exit 2
fi

build=$(mktemp -d)
trap 'rm -rf "$build"' EXIT

"$CC" -std=gnu11 -O1 -Wall -Wextra -Wno-unused-parameter \
    -DQMK_KEYBOARD_H='"qmk_keyboard_stub.h"' \
    -I"$here/sim" -I"$keymap" \
    -I"$qmk/quantum" -I"$qmk/quantum/keymap_extras" -I"$qmk/quantum/sequencer" \
    -o "$build/sim" "$here/sim/sim.c"

if [ "${1:-}" = "--trace" ]; then
    exec "$build/sim" "$@"
fi

if [ "$#" -gt 0 ]; then
    "$build/sim" --corrections "$here/cases/corrections.tsv" "$@"
else
    "$build/sim" --corrections "$here/cases/corrections.tsv" "$here"/cases/brief-*.tsv \
        --additional "$here"/cases/firmware.tsv
fi
