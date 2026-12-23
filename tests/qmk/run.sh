#!/bin/sh
# Build and run the event-level tests: raw, timed presses and releases through
# QMK's own tap-hold, combo and Caps Word code, with this keymap's keymap.c and
# config.h. Uses QMK's native test framework straight from the QMK tree.
#
#   tests/qmk/run.sh
#
# Two builds of the same tests: the keymap as config.h has it, and for
# comparison the same without HD_FLOW_TAP_AFTER_ADAPTIVE.
#
# Needs make, gcc and g++ on PATH, and lib/googletest checked out
# (qmk git-submodule). On NixOS:
#
#   nix-shell -p gcc gnumake --run tests/qmk/run.sh
#
# Synthetic input only: nothing here touches a real keyboard or the session.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
qmk=${QMK_HOME:-$(cd "$here/../../../../../.." && pwd)}

for tool in make gcc g++; do
    if ! command -v "$tool" >/dev/null 2>&1; then
        echo "tests/qmk/run.sh: no $tool on PATH. Try: nix-shell -p gcc gnumake --run tests/qmk/run.sh" >&2
        exit 2
    fi
done
if [ ! -f "$qmk/lib/googletest/googletest/include/gtest/gtest.h" ]; then
    echo "tests/qmk/run.sh: googletest is missing from $qmk/lib. Run: qmk git-submodule" >&2
    exit 2
fi

# QMK's test build wants a path relative to its own root.
case "$here" in
    "$qmk"/*) rel=${here#"$qmk"/} ;;
    *) echo "tests/qmk/run.sh: this keymap is not inside the QMK tree at $qmk" >&2; exit 2 ;;
esac

status=0
run() { # output-name [extra make variables]
    output=$1
    shift
    echo "== $output  (QMK $(git -C "$qmk" describe --tags --always 2>/dev/null))"
    make -r -R -C "$qmk" -f builddefs/build_test.mk \
        TEST=vibranium_f TEST_OUTPUT="$output" TEST_PATH="$rel/vibranium_f" \
        FULL_TESTS=vibranium_f SILENT=true COLOR=false QMK_BIN=qmk "$@" >"$qmk/.build/$output.build.log" 2>&1 || {
        tail -40 "$qmk/.build/$output.build.log" >&2
        echo "tests/qmk/run.sh: build failed, full log in $qmk/.build/$output.build.log" >&2
        exit 2
    }
    "$qmk/.build/test/$output.elf" --gtest_brief=1 || status=1
}

# As flashed, then without Flow Tap after an adaptive key. The tests that
# differ between the two say so with #ifdef HD_FLOW_TAP_AFTER_ADAPTIVE, and
# each build prints which of the two it is.
run vibranium_f_events
run vibranium_f_events_no_flow_tap_after_adaptive HD_VARIANT=no_flow_tap_after_adaptive

exit $status
