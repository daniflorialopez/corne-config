// Stands in for tests/test_common/keymap.c, which QMK's keymap introspection
// includes as KEYMAP_C. This directory is searched first, so this file wins --
// and all it does is pull in the real keymap.c, unmodified, with the two things
// the test keyboard lacks: a keyboard header and the Corne layout macro.
#include "quantum.h"

#define QMK_KEYBOARD_H "quantum.h"

// The test keyboard is a bare 4 x 10 matrix and the Corne mini has forty keys,
// so the layout macro simply fills the matrix in argument order. Every use of
// it -- the layers and the Chordal Hold handedness table -- goes through this
// same mapping, so they stay consistent with each other.
#define LAYOUT_split_3x5_3_ex2( \
    a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, \
    b0, b1, b2, b3, b4, b5, b6, b7, b8, b9, \
    c0, c1, c2, c3, c4, c5, c6, c7, c8, c9, \
    d0, d1, d2, d3, d4, d5, d6, d7, d8, d9) \
    { \
        {a0, a1, a2, a3, a4, a5, a6, a7, a8, a9}, \
        {b0, b1, b2, b3, b4, b5, b6, b7, b8, b9}, \
        {c0, c1, c2, c3, c4, c5, c6, c7, c8, c9}, \
        {d0, d1, d2, d3, d4, d5, d6, d7, d8, d9}, \
    }

#include "../../../keymap.c"

// Hand Swap needs a table from the keyboard, and the test keyboard has none.
// The forty keys sit in the matrix in the order of the layout macro above, so
// the mirror image is worked out per row of the real board: twelve keys, twelve
// keys, ten keys, six thumbs.
#define VIB_MIRROR(i) ((i) < 12 ? 11 - (i) : (i) < 24 ? 35 - (i) : (i) < 34 ? 57 - (i) : 73 - (i))
#define VIB_SWAP(i) {VIB_MIRROR(i) % 10, VIB_MIRROR(i) / 10}  // keypos_t is {col, row}
#define VIB_SWAP_ROW(i) {VIB_SWAP(i), VIB_SWAP(i + 1), VIB_SWAP(i + 2), VIB_SWAP(i + 3), VIB_SWAP(i + 4), VIB_SWAP(i + 5), VIB_SWAP(i + 6), VIB_SWAP(i + 7), VIB_SWAP(i + 8), VIB_SWAP(i + 9)}

const keypos_t PROGMEM hand_swap_config[MATRIX_ROWS][MATRIX_COLS] = {VIB_SWAP_ROW(0), VIB_SWAP_ROW(10), VIB_SWAP_ROW(20), VIB_SWAP_ROW(30)};

// Boot. On the test platform the jump to the bootloader is an empty function,
// so the keyboard carries on; this counts how often it was asked for. QMK
// calls shutdown_kb() on the way, and nothing else here defines it.
static uint8_t vib_boot_count = 0;

bool shutdown_kb(bool jump_to_bootloader) {
    vib_boot_count += jump_to_bootloader;
    return shutdown_user(jump_to_bootloader);
}

uint8_t vib_boots(void) {
    return vib_boot_count;
}

// ---- What the C++ side needs from inside this translation unit ----------------

// The base-layer keys by the names the simulator's case files use. The macros
// (HRM_T, HD_MAGIC, ...) only exist in here.
static const struct {
    const char *name;
    uint16_t    keycode;
} vib_names[] = {
    {"x", KC_X},   {"w", KC_W},   {"m", KC_M},   {"g", KC_G},   {"j", KC_J},
    {"s", HRM_S},  {"c", HRM_C},  {"n", HRM_N},  {"t", HRM_T},  {"k", KC_K},
    {"f", KC_F},   {"p", KC_P},   {"l", KC_L},   {"d", KC_D},   {"v", KC_V},
    {"a", HRM_A},  {"e", HRM_E},  {"i", HRM_I},  {"h", HRM_H},
    {"u", KC_U},   {"o", O_NUM},  {"y", KC_Y},   {"b", KC_B},   {"r", R_NUM},
    {"Magic", HD_MAGIC},   {"More", HD_MORE},      {"Arcane", HD_ARCANE},
    {"Space", SPC_SYM},    {"Repeat", REP_NAV},    {"Bspc", KC_BSPC},
    {"CapsWord", CW_TOGG}, {"Period", P_DOT_SLSH}, {"Comma", P_COMM_QUES},
    {"Apostrophe", P_QUOT_DQUO}, {"Esc", KC_ESC},  {"Enter", KC_ENT},
    // The extra columns. "Sys" is the left one of the two and "SysRight" the
    // other: the fixture takes the second key that holds SYS for that name.
    {"Lang", LANG},        {"Tab", KC_TAB},        {"Sys", SYS},     {"SysRight", SYS},
};

uint16_t vib_keycode(const char *name) {
    for (uint8_t i = 0; i < ARRAY_SIZE(vib_names); i++) {
        if (strcmp(name, vib_names[i].name) == 0) {
            return vib_names[i].keycode;
        }
    }
    return KC_NO;
}

// The keymap keeps state between key presses; the tests share one process.
void vib_reset(void) {
    hd_ctx_clear();
    hd_accent_base        = KC_NO;
    hd_accent_step        = 0;
    hd_accent_upper       = false;
    hd_repeat_last        = KC_NO;
    hd_repeat_mods        = 0;
    hd_repeat_chosen      = false;
    hd_repeat_seq         = NULL;
    hd_repeat_seq_shifted = false;
    hd_rev_ok             = false;
    hd_switching          = false;
    set_last_keycode(KC_NO);  // QMK's own history, which Alt Repeat reads
    caps_word_off();
    hd_sys_locked         = false;
    hd_sys_held           = false;
    hd_sym_fresh          = false;
    layer_clear();            // QMK's own clean-up ran while the lock held _SYS on
    combo_enable();           // Sys + F switches the chords off
    swap_hands_off();         // Sys + More swaps the hands
    vib_boot_count = 0;
    if (get_highest_layer(default_layer_state) != _BASE) {
        default_layer_set((layer_state_t)1 << _BASE);
    }
}

// The layers by the names the tests use.
static int8_t vib_layer(const char *name) {
    static const struct {
        const char *name;
        uint8_t     layer;
    } layers[] = {
        {"BASE", _BASE}, {"QWERTY", _QWERTY}, {"NAV", _NAV}, {"SYM", _SYM}, {"NUM", _NUM}, {"QFN", _QFN}, {"LANG", _LANG}, {"SYS", _SYS}, {"MOUSE", _MOUSE},
    };
    for (uint8_t i = 0; i < ARRAY_SIZE(layers); i++) {
        if (strcmp(name, layers[i].name) == 0) {
            return layers[i].layer;
        }
    }
    return -1;
}

// What Sys -> QWERTY does, without the write to EEPROM.
void vib_default_layer(const char *name) {
    default_layer_set((layer_state_t)1 << vib_layer(name));
}

bool vib_layer_on(const char *name) {
    return layer_state_is(vib_layer(name));
}

bool vib_default_layer_is(const char *name) {
    return get_highest_layer(default_layer_state) == vib_layer(name);
}

// What QMK calls when the host wakes the keyboard up, or enumerates it again.
void vib_wake(void) {
    suspend_wakeup_init_user();
}

bool vib_combos_on(void) {
    return is_combo_enabled();
}

bool vib_hands_swapped(void) {
    return is_swap_hands_on();
}

void vib_swap_hands(bool on) {
    if (on) {
        swap_hands_on();
    } else {
        swap_hands_off();
    }
}

// Repeat's memory, read without tapping Repeat: the key it would send and the
// modifiers with it, whether it holds a Compose character instead, and whether
// Reverse Repeat has a command to reverse.
uint16_t vib_repeat_key(void) {
    return hd_repeat_last;
}

uint8_t vib_repeat_mods(void) {
    return hd_repeat_mods;
}

bool vib_repeat_compose(void) {
    return hd_repeat_seq != NULL;
}

bool vib_reverse_open(void) {
    return hd_rev_ok;
}

// QMK's own history, which the Alt Repeat of the QWERTY route reads.
uint16_t vib_qmk_last_key(void) {
    return get_last_keycode();
}

// How many positions a layer assigns: everything on it that is not transparent.
uint8_t vib_keys_on(const char *name) {
    const int8_t layer = vib_layer(name);
    uint8_t      count = 0;
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            count += keymaps[layer][row][col] != KC_TRNS;
        }
    }
    return count;
}

// ---- QWERTY v2 ----------------------------------------------------------------

// A layer's number by its name, for looking at the keymaps[] array, or -1.
int8_t vib_layer_number(const char *name) {
    return vib_layer(name);
}

// Unplugged and plugged in again: everything the keyboard holds in RAM is
// gone, and the default layer is read back from EEPROM the way QMK does it at
// power-up (quantum/keyboard.c: eeconfig_read_default_layer, default_layer_set).
void vib_power_cycle(void) {
    vib_reset();
    default_layer_set((layer_state_t)eeconfig_read_default_layer());
}

// Whether a one-shot layer is waiting for its key.
bool vib_oneshot_layer_armed(void) {
    return is_oneshot_layer_active();
}

// What a layer has on the position of a base-layer key, by that key's name:
// the entry of keymaps[] itself, transparent or not.
uint16_t vib_keycode_at(const char *layer, const char *name) {
    const uint16_t keycode = vib_keycode(name);
    int8_t         skip    = strcmp(name, "SysRight") == 0 ? 1 : 0;
    for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
        for (uint8_t col = 0; col < MATRIX_COLS; col++) {
            if (keycode != KC_NO && keymaps[_BASE][row][col] == keycode && skip-- == 0) {
                return keymaps[vib_layer(layer)][row][col];
            }
        }
    }
    return KC_NO;
}
