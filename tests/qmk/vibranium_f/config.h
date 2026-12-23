// Configuration for the event-level tests: QMK's 4 x 10 test matrix, and on
// top of it the keymap's OWN config.h, so the tapping term, Flow Tap term,
// combo terms, Permissive Hold and Chordal Hold are the ones that get flashed.
#pragma once

#include "test_common.h"

#include "../../../config.h"

// The comparison build of tests/qmk/run.sh: the same keymap with QMK's default
// Flow Tap rule, to keep on record what HD_FLOW_TAP_AFTER_ADAPTIVE changes.
// This is the only setting the tests ever take away from the real config.h.
#ifdef HD_TEST_WITHOUT_FLOW_TAP_AFTER_ADAPTIVE
#    undef HD_FLOW_TAP_AFTER_ADAPTIVE
#endif
