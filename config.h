#pragma once

#define TAPPING_TERM 250
#define QUICK_TAP_TERM 0
#define FLOW_TAP_TERM 150

#define COMBO_TERM 55
#define COMBO_TERM_PER_COMBO
#define COMBO_MUST_TAP_PER_COMBO

#define PERMISSIVE_HOLD
#define CHORDAL_HOLD

// Magic, More and Arcane count as the preceding typing key for Flow Tap, so a
// home-row letter typed straight after one of them is settled as a tap:
// "t Magic e n" rolled is "then", not "th" and Gui+N. No timing value changes.
// See get_flow_tap_term() in keymap.c for what it costs, and tests/qmk for
// both builds side by side.
//
// Switched on 2026-12-23 on synthetic evidence; the keyboard has still to
// confirm it. Commenting this line out gives QMK's default back.
#define HD_FLOW_TAP_AFTER_ADAPTIVE

// No UNICODE_SELECTED_MODES: accented characters go out as Compose sequences
// instead of Unicode codepoints. See the Compose block at the top of keymap.c
// for why, and for the one xkb option this depends on.

// Mouse Keys: the pointer's top speed, 8 where QMK's default is 10. On trial
// (MOUSE design v1.1 of 29 December 2026): long holds of a direction felt too
// fast. A step at the top is 64 instead of 80, and because the ramp keeps its
// length it is gentler all the way up. The first step, the delay, the
// interval and everything about the wheel are QMK's defaults and stay so.
// Deleting the line gives the 10 back; tests/qmk/vibranium_f/test_mouse_speed.cpp
// has both ramps as numbers.
#define MOUSEKEY_MAX_SPEED 8
