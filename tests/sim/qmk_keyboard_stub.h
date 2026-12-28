// Stand-in for QMK_KEYBOARD_H, for the host-side simulator only.
//
// keymap.c is compiled unmodified; this header gives it the handful of QMK
// types, macros and prototypes it touches. The keycode values are the real
// ones, pulled from the QMK tree, so a rule keyed on S(KC_8) means the same
// thing here as on the board. Everything behavioural -- the mods, the HID
// report, Caps Word -- is modelled in sim.c.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "keycodes.h"
#include "modifiers.h"
#include "quantum_keycodes.h"

#include "config.h"

#define PROGMEM
#define ARRAY_SIZE(array) (sizeof(array) / sizeof((array)[0]))

#ifndef MOD_BIT
#    define MOD_BIT(code) (1 << ((code)&0x07))
#endif

// One row of forty keys: the layout macro just lists its arguments in order,
// which is all the simulator needs to find the key that types a letter.
#define MATRIX_ROWS 1
#define MATRIX_COLS 40
#define LAYOUT_split_3x5_3_ex2(...) \
    {                               \
        { __VA_ARGS__ }             \
    }

// quantum/keyboard.h
typedef enum keyevent_type_t { TICK_EVENT = 0, KEY_EVENT = 1, ENCODER_CW_EVENT = 2, ENCODER_CCW_EVENT = 3, COMBO_EVENT = 4 } keyevent_type_t;

typedef struct {
    uint8_t col;
    uint8_t row;
} keypos_t;

typedef struct keyevent_t {
    keypos_t        key;
    uint16_t        time;
    keyevent_type_t type;
    bool            pressed;
} keyevent_t;

static inline bool IS_COMBOEVENT(const keyevent_t event) {
    return event.type == COMBO_EVENT;
}

// quantum/action.h
typedef struct {
    bool    interrupted : 1;
    bool    speculated : 1;
    bool    reserved1 : 1;
    bool    reserved0 : 1;
    uint8_t count : 4;
} tap_t;

typedef struct keyrecord_t {
    keyevent_t event;
    tap_t      tap;
    uint16_t   keycode;
} keyrecord_t;

// quantum/process_keycode/process_combo.h
typedef struct combo_t {
    const uint16_t *keys;
    uint16_t        keycode;
} combo_t;

#define COMBO_END 0
#define COMBO(ck, ca) \
    { .keys = &(ck)[0], .keycode = (ca) }

// quantum/action_util.h
uint8_t get_mods(void);
void    set_mods(uint8_t mods);
void    clear_mods(void);
uint8_t get_weak_mods(void);
void    set_weak_mods(uint8_t mods);
void    clear_weak_mods(void);
uint8_t get_oneshot_mods(void);
void    set_oneshot_mods(uint8_t mods);
void    clear_oneshot_mods(void);
void    send_keyboard_report(void);

void    add_weak_mods(uint8_t mods);
void    del_weak_mods(uint8_t mods);

// quantum/action.h
void tap_code(uint8_t code);
void tap_code16(uint16_t code);
void unregister_code(uint8_t code);

typedef enum { ONESHOT_PRESSED = 0b01, ONESHOT_OTHER_KEY_PRESSED = 0b10 } oneshot_fullfillment_t;
void clear_oneshot_layer_state(oneshot_fullfillment_t state);

// quantum/caps_word.h
bool is_caps_word_on(void);
void caps_word_off(void);

// quantum/action_layer.h and quantum/repeat_key.h. Only so that the _NAV code
// of keymap.c -- the window switcher and Reverse Repeat -- still compiles
// here. The simulator has no layers and no commands: it never presses a _NAV
// key, so none of this is reached. tests/qmk is where _NAV is tested.
typedef uint16_t layer_state_t;
bool   layer_state_cmp(layer_state_t state, uint8_t layer);
int8_t get_repeat_key_count(void);
void   set_last_keycode(uint16_t keycode);

// The same for the Sys lock: it compiles here and can never be made here.
// Every event the simulator delivers carries the time 0, so no Space hold
// ever counts as settled. tests/qmk is where the lock is tested.
extern layer_state_t layer_state;
extern layer_state_t default_layer_state;
void                 layer_on(uint8_t layer);
void                 layer_off(uint8_t layer);
uint8_t              get_highest_layer(layer_state_t state);
#define TIMER_DIFF_16(a, b) ((uint16_t)((a) - (b)))

// quantum/action_tapping.h. Only so that keymap.c still compiles here with
// HD_FLOW_TAP_AFTER_ADAPTIVE switched on; nothing in the simulator resolves a
// tap-hold, so it is never called.
bool is_flow_tap_key(uint16_t keycode);
