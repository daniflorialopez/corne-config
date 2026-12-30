#include QMK_KEYBOARD_H
#include "process_repeat_key.h"

// Default layers (_BASE, _QWERTY) must stay below all momentary layers:
// the default layer is looked up at its bit position, so a high default
// layer shadows every layer beneath it.
//
// _QFN is the Fn layer of QWERTY and of nothing else. It sits where it does
// for its rank: above _NAV, and below _LANG, _SYS and _MOUSE -- the rank
// _SYM had on QWERTY while QWERTY's right inner thumb still held that.
enum layers {
    _BASE,
    _QWERTY,
    _NAV,
    _SYM,
    _NUM,
    _QFN,
    _LANG,
    _SYS,
    _MOUSE
};

// Nine layers need a layer state wider than eight bits. QMK's default is
// sixteen; a keyboard or a config.h that asked for LAYER_STATE_8BIT would
// silently lose _MOUSE, the highest one.
_Static_assert(sizeof(layer_state_t) * 8 > _MOUSE, "the layer state has no bit for _MOUSE");

#define NAV     MO(_NAV)
#define QFN     MO(_QFN)
#define LANG    OSL(_LANG)
#define SYS     MO(_SYS)
#define MOUSE_TG TG(_MOUSE)
#define VIBRA   PDF(_BASE)
#define QWERTY  PDF(_QWERTY)

// Home-row mods for Vibranium-f home block
#define HRM_S   LALT_T(KC_S)
#define HRM_C   LCTL_T(KC_C)
#define HRM_N   LGUI_T(KC_N)
#define HRM_T   LSFT_T(KC_T)

#define HRM_A   LSFT_T(KC_A)
#define HRM_E   LGUI_T(KC_E)
#define HRM_I   LCTL_T(KC_I)
#define HRM_H   LALT_T(KC_H)

// Home-row mods of QWERTY (QWERTY v2): the same modifier on the same position
// as above, so Alt Ctrl Gui Shift from the left pinky inwards and Shift Gui
// Ctrl Alt from the right index outwards, with the left-hand modifier codes
// on both hands. G and H, the inner columns, are plain. Nothing about their
// timing is set here: they are decided by the same tapping term, Permissive
// Hold, Chordal Hold and Flow Tap as the eight above.
#define QH_A    LALT_T(KC_A)
#define QH_S    LCTL_T(KC_S)
#define QH_D    LGUI_T(KC_D)
#define QH_F    LSFT_T(KC_F)

#define QH_J    LSFT_T(KC_J)
#define QH_K    LGUI_T(KC_K)
#define QH_L    LCTL_T(KC_L)
#define QH_SCLN LALT_T(KC_SCLN)

// Shortcuts
//
// Copy and Paste are Ctrl+Insert and Shift+Insert, not Ctrl+C and Ctrl+V: the
// same chords copy and paste in a terminal, where Ctrl+C interrupts, and they
// are what the NixOS Super+C / Super+V remaps send. Ctrl+C and Ctrl+V stay on
// the base layer, as the home-row Ctrl with c or v.
#define UNDO    C(KC_Z)
#define REDO    C(S(KC_Z))
#define CUT     C(KC_X)
#define COPY    C(KC_INS)
#define PASTE   S(KC_INS)
#define SAVE    C(KC_S)
#define FIND    C(KC_F)

#define S_TAB   S(KC_TAB)
#define PREVT   C(S(KC_TAB))
#define NEXTT   C(KC_TAB)
#define ALT_TAB A(KC_TAB)
#define ALT_STAB A(S(KC_TAB))

#define WORD_L  C(KC_LEFT)
#define WORD_R  C(KC_RGHT)
#define SELW_L  C(S(KC_LEFT))
#define SELW_R  C(S(KC_RGHT))
#define C_DEL   C(KC_DEL)
#define C_BSPC  C(KC_BSPC)

#define REP_NAV   LT(_NAV, KC_F24)

// Layer-tap keys. Only the thumbs and one right-hand subhome key remain:
// every other subhome layer-tap was removed because a mistimed hold on a
// letter key is the misfire that hurts most.
#define R_NUM   LT(_NUM, KC_R)    // left inner thumb
#define SPC_SYM LT(_SYM, KC_SPC)  // right middle thumb
#define O_NUM   LT(_NUM, KC_O)    // right-hand subhome access to _NUM

// -----------------------------------------------------------------------------
// Compose sequences
// -----------------------------------------------------------------------------
// Accented characters used to go out as raw Unicode codepoints under
// UNICODE_MODE_LINUX, which types Ctrl+Shift+U, then the hex digits, then
// Enter -- and relies on an IBus daemon to swallow that and hand back one
// character. There is no IBus on this machine: Wayland under Hyprland with
// GTK_IM_MODULE/QT_IM_MODULE/XMODIFIERS all unset. So nothing intercepted the
// chord. A terminal drops Shift when computing the control code, saw a bare
// Ctrl+U, and ran readline's unix-line-discard -- hence the disappearing
// lines -- and then the hex digits arrived as literal text.
//
// The Compose key is resolved by libxkbcommon inside each client, so it needs
// no daemon and behaves the same in a terminal, a browser and an Electron app.
// It is also three keycodes instead of ten, which closes the race between the
// backspace and the character meant to replace it.
//
// REQUIRES `compose:menu` in the xkb options, which maps the Menu key to
// Multi_key. Under home-manager:
//
//     wayland.windowManager.hyprland.settings.input.kb_options = "compose:menu";
//
// Every sequence below was taken from the system Compose file and assumes a
// `us` base layout.
#define COMPOSE KC_APP

// How the uppercase form of a sequence is spelled.
enum hd_compose_case {
    HD_CASE_NONE,    // no uppercase form -- punctuation and symbols
    HD_CASE_SECOND,  // shift the second key:  Compose ' A  -> A-acute
    HD_CASE_BOTH     // shift both keys:       Compose S S  -> capital sharp s
};

typedef struct {
    uint16_t first;
    uint16_t second;
    uint8_t  cased;
} hd_compose_seq_t;

// Custom keycodes
enum custom_keycodes {
    P_DOT_SLSH = SAFE_RANGE,
    P_COMM_QUES,
    P_QUOT_DQUO,

    HD_MAGIC,
    HD_MORE,
    HD_ARCANE,
    SEL_WORD,
    SEL_LINE,
    KILL_LINE,

    // _NAV only: the window switcher and Reverse Repeat.
    NAV_WIN,
    NAV_REV,

    // Compose characters, used by the Language layer. The accented vowels must
    // stay as three blocks of five in a-e-i-o-u order: hd_accented_vowel_seq()
    // indexes them arithmetically rather than switching on every combination.
    XC_AACU, XC_EACU, XC_IACU, XC_OACU, XC_UACU,
    XC_AGRV, XC_EGRV, XC_IGRV, XC_OGRV, XC_UGRV,
    XC_AUML, XC_EUML, XC_IUML, XC_OUML, XC_UUML,

    XC_ENYE, XC_CCED, XC_ESZ,
    XC_IEXC, XC_IQUE, XC_EURO, XC_MDOT,
    XC_LAST
};

#define XC_FIRST  XC_AACU
#define HD_SEQ(xc) (&hd_compose_table[(xc) - XC_FIRST])

static const hd_compose_seq_t hd_compose_table[XC_LAST - XC_FIRST] = {
    [XC_AACU - XC_FIRST] = {KC_QUOT,    KC_A,       HD_CASE_SECOND},  // á Á   Compose ' a
    [XC_EACU - XC_FIRST] = {KC_QUOT,    KC_E,       HD_CASE_SECOND},  // é É
    [XC_IACU - XC_FIRST] = {KC_QUOT,    KC_I,       HD_CASE_SECOND},  // í Í
    [XC_OACU - XC_FIRST] = {KC_QUOT,    KC_O,       HD_CASE_SECOND},  // ó Ó
    [XC_UACU - XC_FIRST] = {KC_QUOT,    KC_U,       HD_CASE_SECOND},  // ú Ú

    [XC_AGRV - XC_FIRST] = {KC_GRV,     KC_A,       HD_CASE_SECOND},  // à À   Compose ` a
    [XC_EGRV - XC_FIRST] = {KC_GRV,     KC_E,       HD_CASE_SECOND},  // è È
    [XC_IGRV - XC_FIRST] = {KC_GRV,     KC_I,       HD_CASE_SECOND},  // ì Ì
    [XC_OGRV - XC_FIRST] = {KC_GRV,     KC_O,       HD_CASE_SECOND},  // ò Ò
    [XC_UGRV - XC_FIRST] = {KC_GRV,     KC_U,       HD_CASE_SECOND},  // ù Ù

    [XC_AUML - XC_FIRST] = {S(KC_QUOT), KC_A,       HD_CASE_SECOND},  // ä Ä   Compose " a
    [XC_EUML - XC_FIRST] = {S(KC_QUOT), KC_E,       HD_CASE_SECOND},  // ë Ë
    [XC_IUML - XC_FIRST] = {S(KC_QUOT), KC_I,       HD_CASE_SECOND},  // ï Ï
    [XC_OUML - XC_FIRST] = {S(KC_QUOT), KC_O,       HD_CASE_SECOND},  // ö Ö
    [XC_UUML - XC_FIRST] = {S(KC_QUOT), KC_U,       HD_CASE_SECOND},  // ü Ü

    [XC_ENYE - XC_FIRST] = {S(KC_GRV),  KC_N,       HD_CASE_SECOND},  // ñ Ñ   Compose ~ n
    [XC_CCED - XC_FIRST] = {KC_COMM,    KC_C,       HD_CASE_SECOND},  // ç Ç   Compose , c
    [XC_ESZ  - XC_FIRST] = {KC_S,       KC_S,       HD_CASE_BOTH},    // ß ẞ   Compose s s
    [XC_IEXC - XC_FIRST] = {S(KC_1),    S(KC_1),    HD_CASE_NONE},    // ¡     Compose ! !
    [XC_IQUE - XC_FIRST] = {S(KC_SLSH), S(KC_SLSH), HD_CASE_NONE},    // ¿     Compose ? ?
    [XC_EURO - XC_FIRST] = {KC_C,       KC_EQL,     HD_CASE_NONE},    // €     Compose c =
    [XC_MDOT - XC_FIRST] = {KC_DOT,     KC_MINS,    HD_CASE_NONE}     // ·     Compose . -
};

_Static_assert(XC_AGRV - XC_AACU == 5 && XC_AUML - XC_AACU == 10,
               "hd_accented_vowel_seq() indexes the accent blocks arithmetically");

// Chordal Hold handedness
// L/R mark true sides; thumbs are exempted with '*'
const char chordal_hold_layout[MATRIX_ROWS][MATRIX_COLS] PROGMEM =
    LAYOUT_split_3x5_3_ex2(
        'L', 'L', 'L', 'L', 'L', 'L',  'R', 'R', 'R', 'R', 'R', 'R',
        'L', 'L', 'L', 'L', 'L', 'L',  'R', 'R', 'R', 'R', 'R', 'R',
        'L', 'L', 'L', 'L', 'L',       'R', 'R', 'R', 'R', 'R',
                       '*', '*', '*',  '*', '*', '*'
    );

// Combos
//
// The old h-digraph combos (TN/CN/SC/WM/GM/FP) are gone. They were horizontal
// chords on adjacent fingers, which a normal letter roll can trigger by
// accident; that is the misfire class this keymap no longer tolerates.
//
// What replaces them is a family of SAME-FINGER VERTICAL combos on the right
// hand. One finger cannot roll vertically at typing speed, so no ordinary
// letter sequence can produce them. Each one is an ALTERNATE home for a
// left-hand letter that is expensive to reach, used at will when the left
// hand is busy -- never a replacement for the base key.
enum combo_events {
    C_Z,
    C_QU,
    C_X,
    C_F,
    C_K,
    C_V,
    C_J,
    C_S
};

const uint16_t PROGMEM z_combo[]  = {KC_J,  KC_G, COMBO_END}; // JG -> Z
const uint16_t PROGMEM qu_combo[] = {HRM_T, KC_K, COMBO_END}; // TK -> Q. Then Magic for qu, More for que.

// Right-hand same-finger vertical combos: alternate homes for x s f j k v.
//
// x is on the MIDDLE finger, not the index, and that is deliberate. The index
// pair is Esc+A, and "Esc then a" is one of the most common sequences in vim --
// leave insert mode, append -- so that chord is the likeliest of the six to be
// struck by accident. Its payload therefore has to be harmless: k just moves
// the cursor up. x deletes a character in normal mode, so it lives on the
// middle-finger pair instead, whose sequence (. then e) is one you essentially
// never type. Swap these two back and a misfire eats your text.
const uint16_t PROGMEM k_combo[] = {KC_ESC,      HRM_A, COMBO_END}; // index top+home
const uint16_t PROGMEM f_combo[] = {HRM_A,       KC_U,  COMBO_END}; // index home+bot
const uint16_t PROGMEM x_combo[] = {P_DOT_SLSH,  HRM_E, COMBO_END}; // mid   top+home
const uint16_t PROGMEM v_combo[] = {HRM_E,       O_NUM, COMBO_END}; // mid   home+bot
const uint16_t PROGMEM j_combo[] = {P_COMM_QUES, HRM_I, COMBO_END}; // ring  top+home
const uint16_t PROGMEM s_combo[] = {HRM_I,       KC_Y,  COMBO_END}; // ring  home+bot

combo_t key_combos[] = {
    [C_Z]  = COMBO(z_combo,  KC_Z),
    [C_QU] = COMBO(qu_combo, KC_Q),
    [C_X]  = COMBO(x_combo,  KC_X),
    [C_F]  = COMBO(f_combo,  KC_F),
    [C_K]  = COMBO(k_combo,  KC_K),
    [C_V]  = COMBO(v_combo,  KC_V),
    [C_J]  = COMBO(j_combo,  KC_J),
    [C_S]  = COMBO(s_combo,  KC_S)
};

uint16_t get_combo_term(uint16_t combo_index, combo_t *combo) {
    switch (combo_index) {
        // Vertical combos. A same-finger pair typed as a sequence (au, eo)
        // is inherently slow, so a short window keeps them out of the way
        // while still being comfortable for a deliberate simultaneous press.
        case C_X:
        case C_F:
        case C_K:
        case C_V:
        case C_J:
        case C_S:
            return 45;
        case C_Z:
        case C_QU:
            return 55;
        default:
            return COMBO_TERM;
    }
}

bool get_combo_must_tap(uint16_t combo_index, combo_t *combo) {
    return true;  // all smart combos are tap-only now
}

// Startup / wake pulse, and the Sys lock light
//
// The lights are off unless one of four things is going on: the blue pulse at
// power-up, the white pulse on waking, the steady red of Boot, and a steady
// dim green for as long as Sys is locked (see "SYS: the lock" further down;
// the flag lives up here because the lights read it).
//
// The green never cuts into a pulse. A pulse that is running finishes first,
// and what it leaves behind is whatever the lock says at that moment.
static bool hd_sys_locked = false;

static void hd_sys_lock(bool on);

#ifdef RGB_MATRIX_ENABLE
static bool     activity_pulse_active = false;
static uint16_t activity_pulse_timer  = 0;
static uint8_t  activity_pulse_hue    = 0;
static uint8_t  activity_pulse_sat    = 0;

// The board caps brightness at 50 (keyboard.json), which is where the pulses
// peak. The lock light sits at about half of that.
#define HD_LOCK_HUE 85
#define HD_LOCK_VAL 24

// What the lights show when no pulse is running: nothing, or the lock.
static void hd_lights_rest(void) {
    if (hd_sys_locked) {
        rgb_matrix_enable_noeeprom();
        rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
        rgb_matrix_sethsv_noeeprom(HD_LOCK_HUE, 255, HD_LOCK_VAL);
    } else {
        rgb_matrix_disable_noeeprom();
    }
}

static void start_activity_pulse(uint8_t hue, uint8_t sat) {
    rgb_matrix_enable_noeeprom();
    rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
    rgb_matrix_sethsv_noeeprom(hue, sat, 1);
    activity_pulse_hue   = hue;
    activity_pulse_sat   = sat;
    activity_pulse_active = true;
    activity_pulse_timer  = timer_read();
}

void keyboard_post_init_user(void) {
    // Older firmware stored _QWERTY as layer 7; after the layer reorder a
    // stale EEPROM default would land on a momentary layer. Reset it.
    if (get_highest_layer(default_layer_state) > _QWERTY) {
        set_single_persistent_default_layer(_BASE);
    }
    start_activity_pulse(170, 200); // blue startup pulse
}

void suspend_power_down_user(void) {
    rgb_matrix_disable_noeeprom();
    activity_pulse_active = false;
}

void housekeeping_task_user(void) {
    if (!activity_pulse_active) {
        return;
    }

    uint16_t t = timer_elapsed(activity_pulse_timer);
    uint8_t v  = 0;

    if (t < 140) {
        v = 8 + (uint8_t)((200 - 8) * t / 140);            // rise
    } else if (t < 1200) {
        v = 200 - (uint8_t)(200 * (t - 140) / 1060);       // fade
    } else {
        activity_pulse_active = false;
        hd_lights_rest();
        return;
    }

    rgb_matrix_sethsv_noeeprom(activity_pulse_hue, activity_pulse_sat, v);
}

bool shutdown_user(bool jump_to_bootloader) {
    if (jump_to_bootloader) {
        rgb_matrix_enable_noeeprom();
        rgb_matrix_mode_noeeprom(RGB_MATRIX_SOLID_COLOR);
        rgb_matrix_sethsv_noeeprom(0, 255, 255); // red
        rgb_matrix_update_pwm_buffers();
    }
    return true;
}
#endif

// The lock has changed. A pulse that is running is left to finish.
static void hd_lock_light(void) {
#ifdef RGB_MATRIX_ENABLE
    if (!activity_pulse_active) {
        hd_lights_rest();
    }
#endif
}

// The host has woken the keyboard up, or taken it back after a reconnect
// that never cut its power. It starts unlocked, like after power-up, and
// with the white pulse.
void suspend_wakeup_init_user(void) {
    hd_sys_lock(false);
#ifdef RGB_MATRIX_ENABLE
    start_activity_pulse(0, 0);
#endif
}

// Helpers

// Caps Word capitalises with WEAK mods, and QMK clears those in action_exec()
// (quantum/action.c:95-98) on every physical press, BEFORE the process_record
// chain. Every custom keycode here then returns false, which skips
// process_caps_word (quantum/quantum.c:355 vs :384 in one && chain), so the
// weak Shift is never re-added. Net effect: mid-CAPS-WORD every completion came
// out lowercase. Anything that emits a letter has to put the Shift back itself.
static inline bool hd_caps_letter(uint16_t keycode) {
    uint16_t basic = QK_MODS_GET_BASIC_KEYCODE(keycode);
    return is_caps_word_on() && basic >= KC_A && basic <= KC_Z;
}

// Erase one character with NO modifiers live. tap_code() emits the CURRENT
// report, so a held Ctrl turned the erase into Ctrl+Backspace and deleted an
// entire WORD; Alt does the same in readline and GTK, and Super goes to the
// compositor under Hyprland. Every replacement-style rule erases before it
// emits, and while the emission helpers all stripped mods, the backspace in
// front of them did not.
static void hd_tap_bspc_unmodded(void) {
    uint8_t mods         = get_mods();
    uint8_t oneshot_mods = get_oneshot_mods();
    uint8_t weak_mods    = get_weak_mods();

    clear_mods();
    clear_oneshot_mods();
    clear_weak_mods();
    send_keyboard_report();

    tap_code(KC_BSPC);

    set_mods(mods);
    set_oneshot_mods(oneshot_mods);
    set_weak_mods(weak_mods);
    send_keyboard_report();
}

static void tap_code16_without_user_shift(uint16_t keycode) {
    uint8_t mods         = get_mods();
    uint8_t oneshot_mods = get_oneshot_mods();
    uint8_t weak_mods    = get_weak_mods();

    // Remove only Shift; preserve Ctrl/Alt/Gui.
    set_mods(mods & ~MOD_MASK_SHIFT);
    set_oneshot_mods(oneshot_mods & ~MOD_MASK_SHIFT);
    // Re-apply Caps Word's shift by hand, but only to letters -- blanket-shifting
    // would turn the punctuation keys' '.' into '>' and ',' into '<'.
    set_weak_mods(hd_caps_letter(keycode) ? (weak_mods | MOD_BIT(KC_LSFT))
                                          : (weak_mods & ~MOD_MASK_SHIFT));
    send_keyboard_report();

    tap_code16(keycode);

    // Restore held physical mods.
    // Do not restore one-shot Shift; this keypress has consumed it.
    set_mods(mods);
    set_oneshot_mods(oneshot_mods & ~MOD_MASK_SHIFT);
    set_weak_mods(weak_mods);
    send_keyboard_report();
}

static inline bool hd_shifted(void) {
    return (get_mods() | get_oneshot_mods()) & MOD_MASK_SHIFT;
}

// Emit one Compose sequence. Every modifier is stripped for the whole run,
// not just Shift: xkbcommon matches on the character each keypress produces,
// so a held Shift turns ' into " and a held Ctrl suppresses the character
// altogether. Either one breaks the match silently and leaves the Compose key
// armed, swallowing whatever is typed next.
static void hd_compose_send(const hd_compose_seq_t *seq, bool shifted) {
    if (seq == NULL) {
        return;
    }

    uint16_t first  = seq->first;
    uint16_t second = seq->second;
    if (shifted && seq->cased != HD_CASE_NONE) {
        second = S(second);
        if (seq->cased == HD_CASE_BOTH) {
            first = S(first);
        }
    }

    uint8_t mods         = get_mods();
    uint8_t oneshot_mods = get_oneshot_mods();
    uint8_t weak_mods    = get_weak_mods();
    clear_mods();
    clear_oneshot_mods();
    // WEAK mods matter here too, and this is the one place where missing them
    // ate a character. Caps Word's weak Shift turned the ',' of "Compose , c"
    // into '<'; <Compose> < C matches no sequence, so xkbcommon aborted it --
    // and the trigger letter had already been backspaced away. Silent swallow,
    // exactly what the comment above says this function exists to prevent.
    clear_weak_mods();
    send_keyboard_report();

    tap_code(COMPOSE);
    tap_code16(first);
    tap_code16(second);

    // Restore held physical mods. Do not restore one-shot Shift; this
    // character has consumed it.
    set_mods(mods);
    set_oneshot_mods(oneshot_mods & ~MOD_MASK_SHIFT);
    set_weak_mods(weak_mods);
    send_keyboard_report();
}

// step 0 acute, 1 grave, 2 diaeresis -- the three blocks of five in the table.
static const hd_compose_seq_t *hd_accented_vowel_seq(uint16_t base, uint8_t step) {
    uint8_t vowel;
    switch (base) {
        case KC_A: vowel = 0; break;
        case KC_E: vowel = 1; break;
        case KC_I: vowel = 2; break;
        case KC_O: vowel = 3; break;
        case KC_U: vowel = 4; break;
        default:   return NULL;
    }
    return &hd_compose_table[(step % 3) * 5 + vowel];
}

// -----------------------------------------------------------------------------
// Repeat memory
// -----------------------------------------------------------------------------
// A private Repeat, because REP_NAV is a custom dual-role key and calling
// tap_code16(QK_REP) from one does not reliably invoke QMK's built-in feature.
//
// It remembers the last CHARACTER THAT REACHED THE HOST, in the case it had:
// either a keycode (which may carry S()) plus the mods held with it, or one
// Compose character. The adaptive keys write here after every emission, so
// Repeat after "tsch" gives another h, and Repeat after a c-cedilla gives
// another c-cedilla rather than a bare c.
//
// It holds the LAST thing done, or nothing. Every key press either writes
// here or blanks it (process_record_user, hd_repeat_keeps): after Enter, Esc
// or a function key there is nothing to replay, rather than the Delete or the
// paste from before that key.
static uint16_t                hd_repeat_last        = KC_NO;
static uint8_t                 hd_repeat_mods        = 0;
static bool                    hd_repeat_chosen      = false;
static const hd_compose_seq_t *hd_repeat_seq         = NULL;
static bool                    hd_repeat_seq_shifted = false;

// A key the user pressed: keep the mods that were held with it.
static void hd_repeat_remember(uint16_t keycode) {
    if (keycode == KC_NO) {
        return;
    }
    hd_repeat_last   = keycode;
    hd_repeat_mods   = get_mods() | get_oneshot_mods();
    hd_repeat_chosen = false;
    hd_repeat_seq    = NULL;
}

// A character that Period, Comma or Apostrophe chose by Shift. The choice is
// already in the keycode -- Shift+Period IS the slash -- so the Shift that
// made it is not kept with it. Kept, it came back on Repeat as Shift+"/", a
// question mark. Ctrl, Alt and Gui are kept: a shortcut is repeated as the
// shortcut it was.
//
// hd_repeat_chosen says the same about a Shift that is down when Repeat is
// tapped: it is set aside for the tap, as the key itself sets it aside.
static void hd_repeat_remember_chosen(uint16_t keycode) {
    hd_repeat_remember(keycode);
    hd_repeat_mods  &= ~MOD_MASK_SHIFT;
    hd_repeat_chosen = true;
}

// A character the firmware typed: its case is already in the keycode.
static void hd_repeat_remember_emitted(uint16_t keycode) {
    hd_repeat_last   = keycode;
    hd_repeat_mods   = 0;
    hd_repeat_chosen = false;
    hd_repeat_seq    = NULL;
}

static void hd_repeat_remember_seq(const hd_compose_seq_t *seq, bool shifted) {
    hd_repeat_seq         = seq;
    hd_repeat_seq_shifted = shifted;
}

// Nothing left to replay: both kinds of memory, the key and the Compose
// character. Repeat is silent until a key is remembered again, and so is
// Reverse Repeat, which reads the same memory. Called when the window
// switcher starts, and at every press that is an action Repeat cannot replay.
static void hd_repeat_forget(void) {
    hd_repeat_last        = KC_NO;
    hd_repeat_mods        = 0;
    hd_repeat_chosen      = false;
    hd_repeat_seq         = NULL;
    hd_repeat_seq_shifted = false;
}

static void hd_do_repeat(void) {
    if (hd_repeat_seq != NULL) {
        hd_compose_send(hd_repeat_seq, hd_repeat_seq_shifted);
        return;
    }
    if (hd_repeat_last == KC_NO) {
        return;
    }

    uint8_t mods         = get_mods();
    uint8_t oneshot_mods = get_oneshot_mods();
    uint8_t held         = mods | oneshot_mods;
    uint8_t extra        = hd_repeat_mods;

    // Repeat returns false from process_record_user, so Caps Word never sees
    // it and never re-adds its weak Shift. Put it back by hand: for a letter,
    // and for the minus, which Caps Word types as an underscore (QMK's
    // caps_word_press_user). A minus that was a shortcut stays the shortcut.
    if (hd_caps_letter(hd_repeat_last) || (is_caps_word_on() && hd_repeat_last == KC_MINS && !(extra & MOD_MASK_CAG))) {
        extra |= MOD_BIT(KC_LSFT);
    }

    // A character Period, Comma or Apostrophe chose is that character whatever
    // Shift is doing now. With the Shift that chose the slash still down,
    // Repeat sent Shift+"/": "/?". The Shift is lifted for the tap and put
    // back after it, like the key does it. Ctrl, Alt and Gui are not touched.
    if (hd_repeat_chosen) {
        held &= ~MOD_MASK_SHIFT;
    }

    // Approximate QMK Repeat behavior: remembered mods are combined with mods
    // currently held while pressing Repeat.
    set_mods(held | extra);
    set_oneshot_mods(0);
    send_keyboard_report();

    tap_code16(hd_repeat_last);

    set_mods(mods);
    set_oneshot_mods(oneshot_mods);
    send_keyboard_report();
}

// -----------------------------------------------------------------------------
// Adaptive keys: Magic, More, Arcane
// -----------------------------------------------------------------------------
// Three keys that act on what was typed immediately before them:
//
//   Magic   right index-inner, home row
//   More    right index-inner, bottom row
//   Arcane  left middle thumb
//
// The whole design rests on ONE piece of state, hd_ctx: what the next adaptive
// press is allowed to act on. It is either
//
//   - a STARTER: a key the user physically tapped, the instant before, or
//   - a CONTINUATION token: "the last thing typed was this exact rule's
//     output", which a handful of rules may extend once, or
//   - nothing.
//
// Four invariants follow from that, and every rule depends on them:
//
// 1. Only a physical tap arms a starter. A key resolved as a HOLD types
//    nothing and arms nothing; a chord's output is a letter nobody pressed and
//    arms nothing (the one exception is q, see HD_AFTER_Q); a key pressed with
//    Ctrl, Alt or Gui is a command, not text.
// 2. Generated text is terminal. Whatever a rule types is never itself a
//    starter -- the s of "ts" cannot become "sh". The only way on is a
//    continuation the rule names explicitly in its `then` field.
// 3. Every other press closes the context: a letter, punctuation, Space,
//    Repeat, Backspace, an arrow, a layer key, any modifier. So an adaptive
//    key can only ever act on the keystroke directly before it, and a stale
//    Backspace is impossible. Shift is deliberately no exception. When QMK
//    resolves a home-row T or A as a hold although a tap was meant, the letter
//    BEFORE it would otherwise stay armed, and the adaptive key rolled inside
//    that hold would rewrite it: "b a" + T-as-Shift + Magic gave "bT". Closing
//    the context turns that misfire into a no-op. Releases never count, so a
//    Shift held from before the starter can be let go at any point.
// 4. No timers. The old engine kept a 220 ms "pending" window for tap-hold
//    keys; it is gone. QMK delivers records in order and only once a tap-hold
//    is resolved, so by the time an adaptive key is processed its starter has
//    always been delivered -- and already sent to the host. That is also why
//    every replacement is "one unmodified Backspace, then the text": there is
//    no window in which the starter could still be held back.
//
// An adaptive press with no rule for the current context does nothing, but it
// still spends the context: "d Arcane More Magic" is "der", not "ders".

#define HD_ON_MAGIC  0
#define HD_ON_MORE   1
#define HD_ON_ARCANE 2

// Continuation tokens. They share hd_ctx with starter keycodes, so they sit
// far above anything hd_starter_keycode() can return.
enum hd_after {
    HD_AFTER_Q = 0xF000,  // a text q: k + Magic, or the T+K chord
    HD_AFTER_NG,          // n + Magic
    HD_AFTER_NS,          // n + More
    HD_AFTER_IS,          // i + Magic
    HD_AFTER_LS,          // l + Magic
    HD_AFTER_LF,          // l + More
    HD_AFTER_GH,          // g + Magic
    HD_AFTER_PH,          // p + Magic
    HD_AFTER_TS,          // t + More
    HD_AFTER_DER,         // d + Arcane
    HD_AFTER_ACCENT       // a vowel Arcane has accented; only Arcane continues
};

static uint16_t hd_ctx         = KC_NO;
static bool     hd_ctx_shifted = false;

// The accent cycle. The case is latched when the cycle starts: the Shift that
// capitalised the vowel is released long before the second Arcane press, so it
// cannot be re-derived per press.
static uint16_t hd_accent_base  = KC_NO;
static uint8_t  hd_accent_step  = 0;
static bool     hd_accent_upper = false;

static void hd_ctx_clear(void) {
    hd_ctx         = KC_NO;
    hd_ctx_shifted = false;
}

// Invariant 1, the modifier half: a key typed under Ctrl, Alt or Gui is a
// command. Arming it let "Ctrl+V, release, Magic" backspace into the document
// that had just been pasted into.
static void hd_arm(uint16_t key) {
    if (key == KC_NO || ((get_mods() | get_oneshot_mods()) & MOD_MASK_CAG)) {
        return;
    }
    hd_ctx         = key;
    hd_ctx_shifted = hd_shifted();
}

// What a key press types, as a starter: the tap side of the dual-role keys,
// letters, digits and the punctuation the code rules use. KC_NO for the rest.
static uint16_t hd_starter_keycode(uint16_t keycode) {
    switch (keycode) {
        // Home-row mod taps.
        case HRM_S: return KC_S;
        case HRM_C: return KC_C;
        case HRM_N: return KC_N;
        case HRM_T: return KC_T;
        case HRM_A: return KC_A;
        case HRM_E: return KC_E;
        case HRM_I: return KC_I;
        case HRM_H: return KC_H;

        // The home-row mod taps of QWERTY. Without these a tapped a s d f
        // j k l or ; was a key Repeat does not know, and blanked its memory
        // where q or g is remembered.
        case QH_A: return KC_A;
        case QH_S: return KC_S;
        case QH_D: return KC_D;
        case QH_F: return KC_F;
        case QH_J: return KC_J;
        case QH_K: return KC_K;
        case QH_L: return KC_L;
        case QH_SCLN: return KC_SCLN;

        // Remaining layer-tap keys.
        case R_NUM: return KC_R;
        case O_NUM: return KC_O;
        case SPC_SYM: return KC_SPC;

        // Letters.
        case KC_A ... KC_Z:
            return keycode;

        // Digits. Needed for 1 + Arcane -> inverted exclamation mark.
        case KC_1 ... KC_0:
            return keycode;

        // Punctuation and shifted punctuation used by the code rules.
        case KC_DOT:
        case KC_COMM:
        case KC_MINS:
        case KC_SLSH:
        case KC_QUOT:
        case KC_SCLN:
        case KC_GRV:
        case KC_EQL:
        case KC_BSLS:
        case KC_LBRC:
        case KC_RBRC:
        case KC_SPC:
        case KC_TAB:
        case S(KC_1):     // !
        case S(KC_2):     // @
        case S(KC_3):     // #
        case S(KC_4):     // $
        case S(KC_8):     // *
        case S(KC_9):     // (
        case S(KC_0):     // )
        case S(KC_COMM):  // <
        case S(KC_DOT):   // >
        case S(KC_SCLN):  // :
        case S(KC_GRV):   // ~
        case S(KC_LBRC):  // {
        case S(KC_RBRC):  // }
            return keycode;
    }
    return KC_NO;
}

// What a key press TYPED, as a starter. hd_starter_keycode() names the key;
// with Shift down a digit or a punctuation key typed its shifted character,
// and the rules are filed under characters. Shift with the 1 of the number
// pad is "!", which takes Magic for "!=" and has nothing on Arcane; filed
// under the key, Arcane replaced it with an inverted mark. A Caps Word minus
// is an underscore. Letters stay as they are -- their case travels in
// hd_ctx_shifted -- and so do Space and Tab.
//
// Only for keys QMK types itself. Period, Comma and Apostrophe choose their
// character by Shift and arm it themselves, with that Shift still down.
static uint16_t hd_typed_starter(uint16_t keycode) {
    uint16_t   typed  = hd_starter_keycode(keycode);
    const bool symbol = (typed >= KC_1 && typed <= KC_0) || (typed >= KC_MINS && typed <= KC_SLSH);
    if (symbol && (hd_shifted() || (typed == KC_MINS && is_caps_word_on()))) {
        typed = S(typed);
    }
    return typed;
}

static uint16_t hd_repeat_normalize_key(uint16_t keycode) {
    uint16_t typed = hd_starter_keycode(keycode);
    if (typed != KC_NO) {
        return typed;
    }

    switch (keycode) {
        // The symbols of _SYM and _NUM that are no starters. No rule follows
        // them, but they are characters like the rest: a key Repeat does not
        // know is not repeated. (Until hd_repeat_keeps it was skipped, and
        // Repeat replayed whatever came BEFORE it -- a Delete, a paste.)
        // tests/qmk sweeps both layers for more of these.
        case S(KC_5):     // %
        case S(KC_6):     // ^
        case S(KC_7):     // &
        case S(KC_EQL):   // +
        case S(KC_MINS):  // _
        case S(KC_BSLS):  // |
            return keycode;

        // Navigation/editing keys that should be repeatable.
        case KC_LEFT: case KC_RGHT: case KC_UP: case KC_DOWN:
        case KC_HOME: case KC_END: case KC_PGUP: case KC_PGDN:
        case KC_BSPC: case KC_DEL: case KC_INS: case S_TAB:
        // F3 alone of the function keys: find-next, on _NUM. Repeat has to
        // carry it out of _NUM, and NAV + More reverses it to Shift+F3.
        case KC_F3:
        case WORD_L: case WORD_R: case SELW_L: case SELW_R:
        case C_BSPC: case C_DEL:
        case UNDO: case REDO: case CUT: case COPY: case PASTE: case SAVE: case FIND:
        case PREVT: case NEXTT: case ALT_TAB: case ALT_STAB:
            return keycode;
    }

    // The keys of the Mouse layer are not here, and that is on purpose. A
    // pointer movement, a scroll or a click is an action Repeat does not
    // replay: it blanks the memory like Enter does (hd_repeat_keeps), so a
    // click is never repeated by the thumb, and the edit from before the
    // visit to Mouse cannot come back after it.
    return KC_NO;
}

// ---- The rules --------------------------------------------------------------
//
// One row per (context, key). `text` is typed lowercase unless Caps Word is on.
// Two characters in it are not literal:
//
//   ^   put an acute accent on the vowel that follows   "i^on" -> i, o-acute, n
//   \1  cursor left (HD_TEXT_LEFT)                      "{}\1" -> {} and step in
//
// An uppercase letter is always uppercase ("I").
//
// HD_APPEND keeps the starter and types after it. HD_REPLACE erases ONE
// character first -- the starter itself, or for a continuation the last letter
// the previous rule generated. HD_COMPOSE is a replacement by one Compose
// character. The _THEN forms arm a continuation; everything else is terminal.
//
// gen-layers.py reads this table to draw the reference, so keep one rule per
// line and keep the macro names.
typedef struct {
    uint16_t    from;   // starter keycode or HD_AFTER_* token
    uint8_t     on;     // HD_ON_MAGIC / HD_ON_MORE / HD_ON_ARCANE
    uint8_t     erase;  // characters to delete first: 0 appends, 1 replaces
    const char *text;   // what to type; NULL when xc is set
    uint16_t    xc;     // or one Compose character, as an XC_* keycode
    uint16_t    then;   // continuation armed afterwards; KC_NO is terminal
} hd_rule_t;

#define HD_TEXT_LEFT "\1"

#define HD_APPEND(from, key, text)             {from, HD_ON_##key, 0, text, KC_NO, KC_NO}
#define HD_APPEND_THEN(from, key, text, then)  {from, HD_ON_##key, 0, text, KC_NO, then}
#define HD_REPLACE(from, key, text)            {from, HD_ON_##key, 1, text, KC_NO, KC_NO}
#define HD_REPLACE_THEN(from, key, text, then) {from, HD_ON_##key, 1, text, KC_NO, then}
#define HD_COMPOSE(from, key, xc)              {from, HD_ON_##key, 1, NULL, xc, KC_NO}

static const hd_rule_t hd_rules[] = {
    // ---- Letters. The trailing comment is the complete text you end up with.
    HD_APPEND      (KC_T,   MAGIC,  "h"),                   // th
    HD_APPEND_THEN (KC_T,   MORE,   "s",    HD_AFTER_TS),   // ts
    HD_APPEND      (KC_T,   ARCANE, "sch"),                 // tsch

    HD_APPEND      (KC_C,   MAGIC,  "h"),                   // ch
    HD_APPEND      (KC_C,   MORE,   "k"),                   // ck
    HD_COMPOSE     (KC_C,   ARCANE, XC_CCED),               // c-cedilla

    HD_APPEND      (KC_S,   MAGIC,  "h"),                   // sh
    HD_APPEND      (KC_S,   MORE,   "ta"),                  // sta
    HD_COMPOSE     (KC_S,   ARCANE, XC_ESZ),                // sharp s

    HD_APPEND      (KC_W,   MAGIC,  "h"),                   // wh
    HD_APPEND      (KC_W,   MORE,   "ith"),                 // with

    HD_APPEND_THEN (KC_G,   MAGIC,  "h",    HD_AFTER_GH),   // gh
    HD_REPLACE     (KC_G,   MORE,   "mal"),                 // mal

    HD_REPLACE     (KC_J,   MORE,   "mil"),                 // mil

    HD_REPLACE     (KC_V,   MAGIC,  "i^on"),                // i-o-acute-n
    HD_REPLACE     (KC_V,   MORE,   "sch"),                 // sch

    HD_APPEND_THEN (KC_P,   MAGIC,  "h",    HD_AFTER_PH),   // ph
    HD_APPEND      (KC_P,   MORE,   "f"),                   // pf

    HD_APPEND      (KC_M,   MAGIC,  "p"),                   // mp
    HD_APPEND      (KC_M,   MORE,   "ent"),                 // ment
    HD_APPEND      (KC_M,   ARCANE, "pl"),                  // mpl

    HD_APPEND_THEN (KC_N,   MAGIC,  "g",    HD_AFTER_NG),   // ng
    HD_APPEND_THEN (KC_N,   MORE,   "s",    HD_AFTER_NS),   // ns
    HD_COMPOSE     (KC_N,   ARCANE, XC_ENYE),               // n-tilde

    HD_APPEND_THEN (KC_L,   MAGIC,  "s",    HD_AFTER_LS),   // ls
    HD_APPEND_THEN (KC_L,   MORE,   "f",    HD_AFTER_LF),   // lf
    HD_REPLACE     (KC_L,   ARCANE, "ml"),                  // ml

    HD_APPEND      (KC_H,   MAGIC,  "ave"),                 // have
    HD_APPEND      (KC_H,   MORE,   "at"),                  // hat
    HD_APPEND      (KC_H,   ARCANE, "aving"),               // having

    HD_APPEND_THEN (KC_I,   MAGIC,  "s",    HD_AFTER_IS),   // is
    HD_APPEND      (KC_I,   MORE,   "ch"),                  // ich

    HD_REPLACE     (KC_A,   MAGIC,  "t"),                   // t   right-hand t
    HD_REPLACE     (KC_Y,   MAGIC,  "s"),                   // s   right-hand s

    HD_APPEND      (KC_E,   MAGIC,  "s"),                   // es
    HD_APPEND      (KC_E,   MORE,   "x"),                   // ex

    HD_APPEND      (KC_R,   MAGIC,  "s"),                   // rs
    HD_APPEND      (KC_X,   MAGIC,  "p"),                   // xp

    HD_APPEND      (KC_D,   MAGIC,  "v"),                   // dv
    HD_REPLACE     (KC_D,   MORE,   "cs"),                  // cs
    HD_APPEND_THEN (KC_D,   ARCANE, "er",   HD_AFTER_DER),  // der

    HD_REPLACE_THEN(KC_K,   MAGIC,  "q",    HD_AFTER_Q),    // q
    HD_REPLACE     (KC_K,   MORE,   "nc"),                  // nc

    // ---- A real, tapped Space. The space itself is never touched.
    HD_APPEND      (KC_SPC, MAGIC,  "the"),                 // the
    HD_APPEND      (KC_SPC, MORE,   "of"),                  // of
    HD_APPEND      (KC_SPC, ARCANE, "I"),                   // I

    // ---- Continuations: one more press, straight after the rule that arms
    // them. A replacement here erases the single letter that rule generated.
    HD_APPEND      (HD_AFTER_Q,   MAGIC, "u"),              // qu
    HD_APPEND      (HD_AFTER_Q,   MORE,  "ue"),             // que
    HD_REPLACE     (HD_AFTER_NG,  MAGIC, "'t"),             // ng   -> n't
    HD_REPLACE     (HD_AFTER_NS,  MORE,  "l"),              // ns   -> nl
    HD_APPEND      (HD_AFTER_IS,  MAGIC, "h"),              // is   -> ish
    HD_REPLACE     (HD_AFTER_LS,  MAGIC, "g"),              // ls   -> lg
    HD_REPLACE     (HD_AFTER_LS,  MORE,  "m"),              // ls   -> lm
    HD_REPLACE     (HD_AFTER_LF,  MORE,  "ves"),            // lf   -> lves
    HD_REPLACE     (HD_AFTER_GH,  MAGIC, "l"),              // gh   -> gl
    HD_REPLACE     (HD_AFTER_PH,  MORE,  "ment"),           // ph   -> pment
    HD_REPLACE     (HD_AFTER_TS,  MORE,  "zt"),             // ts   -> tzt
    HD_APPEND      (HD_AFTER_DER, MAGIC, "s"),              // der  -> ders

    // ---- Code and punctuation.
    HD_APPEND      (KC_DOT,     MAGIC, "/"),                // ./
    HD_APPEND      (KC_MINS,    MAGIC, ">"),                // ->
    HD_APPEND      (KC_SLSH,    MAGIC, "*"),                // /*
    HD_APPEND      (S(KC_8),    MAGIC, "/"),                // */
    HD_APPEND      (KC_COMM,    MAGIC, " "),                // comma-space
    HD_APPEND      (S(KC_SCLN), MAGIC, " "),                // colon-space
    HD_APPEND      (S(KC_1),    MAGIC, "="),                // !=
    HD_APPEND      (S(KC_COMM), MAGIC, "="),                // <=
    HD_APPEND      (S(KC_DOT),  MAGIC, "="),                // >=
    HD_APPEND      (S(KC_GRV),  MAGIC, "/"),                // ~/
    HD_APPEND      (S(KC_4),    MAGIC, "{}" HD_TEXT_LEFT),  // ${} cursor inside

    HD_COMPOSE     (KC_1,       ARCANE, XC_IEXC),           // inverted !
    HD_COMPOSE     (S(KC_SLSH), ARCANE, XC_IQUE),           // inverted ?
    HD_COMPOSE     (S(KC_2),    ARCANE, XC_EURO),           // euro
    HD_COMPOSE     (KC_SCLN,    ARCANE, XC_MDOT),           // middle dot
    HD_COMPOSE     (KC_DOT,     ARCANE, XC_MDOT),           // middle dot
};

_Static_assert(ARRAY_SIZE(hd_rules) < UINT8_MAX, "hd_find_rule() indexes with a uint8_t");

static const hd_rule_t *hd_find_rule(uint16_t from, uint8_t on) {
    for (uint8_t i = 0; i < ARRAY_SIZE(hd_rules); i++) {
        if (hd_rules[i].from == from && hd_rules[i].on == on) {
            return &hd_rules[i];
        }
    }
    return NULL;
}

// ---- Emission ---------------------------------------------------------------

static uint16_t hd_char_keycode(char c) {
    if (c >= 'a' && c <= 'z') {
        return KC_A + (c - 'a');
    }
    if (c >= 'A' && c <= 'Z') {
        return S(KC_A + (c - 'A'));
    }
    switch (c) {
        case ' ':  return KC_SPC;
        case '\'': return KC_QUOT;
        case '/':  return KC_SLSH;
        case '=':  return KC_EQL;
        case '*':  return S(KC_8);
        case '>':  return S(KC_DOT);
        case '{':  return S(KC_LBRC);
        case '}':  return S(KC_RBRC);
    }
    return KC_NO;
}

// Type a rule's text with NOTHING held, then put the mods back. Stripping every
// modifier -- not only Shift -- is what lets a Shift held through the request
// capitalise the first letter and nothing after it, and it is what keeps Caps
// Word's weak Shift from rewriting the apostrophe of "n't".
//
// upper_first capitalises the first letter; Caps Word capitalises all of them.
static void hd_type(const char *text, bool upper_first) {
    const bool caps = is_caps_word_on();

    uint8_t mods         = get_mods();
    uint8_t oneshot_mods = get_oneshot_mods();
    uint8_t weak_mods    = get_weak_mods();
    clear_mods();
    clear_oneshot_mods();
    clear_weak_mods();
    send_keyboard_report();

    for (const char *p = text; *p != '\0'; p++) {
        const bool upper = caps || upper_first;
        upper_first      = false;

        if (*p == HD_TEXT_LEFT[0]) {
            tap_code(KC_LEFT);
            continue;
        }
        if (*p == '^') {
            p++;
            const hd_compose_seq_t *seq = hd_accented_vowel_seq(hd_char_keycode(*p), 0);
            hd_compose_send(seq, upper);
            hd_repeat_remember_seq(seq, upper);
            continue;
        }

        uint16_t kc = hd_char_keycode(*p);
        if (upper && kc >= KC_A && kc <= KC_Z) {
            kc = S(kc);
        }
        tap_code16(kc);
        hd_repeat_remember_emitted(kc);
    }

    // Do not restore one-shot Shift; this output has consumed it.
    set_mods(mods);
    set_oneshot_mods(oneshot_mods & ~MOD_MASK_SHIFT);
    set_weak_mods(weak_mods);
    send_keyboard_report();
}

static inline bool hd_is_arcane_vowel(uint16_t kc) {
    return kc == KC_A || kc == KC_E || kc == KC_I || kc == KC_O || kc == KC_U;
}

// a/e/i/o/u + Arcane -> acute, again -> grave, again -> diaeresis, and round.
// Replacement-style and timer-free: it advances only because the press before
// it was also Arcane on the same vowel.
static void hd_arcane_vowel(uint16_t from, bool shifted) {
    if (from == HD_AFTER_ACCENT) {
        hd_accent_step = (hd_accent_step + 1) % 3;
    } else {
        hd_accent_base  = from;
        hd_accent_step  = 0;
        hd_accent_upper = shifted || is_caps_word_on();
    }

    const hd_compose_seq_t *seq = hd_accented_vowel_seq(hd_accent_base, hd_accent_step);
    hd_tap_bspc_unmodded();
    hd_compose_send(seq, hd_accent_upper);
    hd_repeat_remember_seq(seq, hd_accent_upper);

    hd_ctx = HD_AFTER_ACCENT;
}

static void hd_adaptive(uint8_t on) {
    const uint16_t from    = hd_ctx;
    const bool     shifted = hd_ctx_shifted;

    // Spent, whatever happens next: a press with no rule still closes the
    // context (invariant 3), and a rule's output is terminal unless it says
    // otherwise (invariant 2).
    hd_ctx_clear();

    if (from == KC_NO) {
        return;
    }

    if (on == HD_ON_ARCANE && (from == HD_AFTER_ACCENT || hd_is_arcane_vowel(from))) {
        hd_arcane_vowel(from, shifted);
        return;
    }

    const hd_rule_t *rule = hd_find_rule(from, on);
    if (rule == NULL) {
        return;
    }

    for (uint8_t i = 0; i < rule->erase; i++) {
        hd_tap_bspc_unmodded();
    }

    if (rule->text == NULL) {
        const hd_compose_seq_t *seq   = HD_SEQ(rule->xc);
        const bool              upper = shifted || is_caps_word_on();
        hd_compose_send(seq, upper);
        hd_repeat_remember_seq(seq, upper);
    } else {
        // A replacement takes the case of the starter it replaced. An append
        // leaves the starter where it is, already in its own case, and a
        // continuation replaces a generated letter, which was lowercase -- so
        // in both of those only Caps Word can capitalise.
        const bool replaces_starter = rule->erase > 0 && from < HD_AFTER_Q;
        hd_type(rule->text, replaces_starter && shifted);
    }

    hd_ctx         = rule->then;
    hd_ctx_shifted = shifted;
}

static bool hd_is_adaptive_key(uint16_t keycode) {
    return keycode == HD_MAGIC || keycode == HD_MORE || keycode == HD_ARCANE;
}

static bool hd_is_tap_hold(uint16_t keycode) {
    switch (keycode) {
        case HRM_S: case HRM_C: case HRM_N: case HRM_T:
        case HRM_A: case HRM_E: case HRM_I: case HRM_H:
        case R_NUM: case O_NUM: case SPC_SYM:
            return true;
        // QWERTY's home row: held, each of them is a modifier and types
        // nothing, so it is no starter and nothing for Repeat to remember.
        case QH_A: case QH_S: case QH_D: case QH_F:
        case QH_J: case QH_K: case QH_L: case QH_SCLN:
            return true;
    }
    return false;
}

// ---- Flow Tap after an adaptive key (HD_FLOW_TAP_AFTER_ADAPTIVE, ON in config.h)
//
// Flow Tap settles a tap-hold key as a tap at once when it follows another
// typing key inside FLOW_TAP_TERM. "Typing key" means is_flow_tap_key(): the
// letters, Space and four punctuation keys. Magic, More and Arcane are none of
// those, so by QMK's default the key typed straight AFTER one of them is
// decided by the tapping term and Permissive Hold alone -- and "t Magic e n"
// with the n rolled inside the e comes out as "th" and Gui+N. tests/qmk has
// that as a test, in its build without the switch.
//
// With HD_FLOW_TAP_AFTER_ADAPTIVE defined, as config.h has it, the three
// adaptive keys also count as the PRECEDING key, and nothing else changes:
//
//   - FLOW_TAP_TERM is the same 150 ms.
//   - The key being decided still has to pass QMK's own is_flow_tap_key(), so
//     its hotkey exclusion (no Flow Tap while Ctrl, Gui or left Alt is held)
//     still applies, and Repeat/Nav -- whose tap side is F24 -- is never
//     touched.
//
// The price is the one already paid after every letter: a hold begun within
// 150 ms of an adaptive key is taken for a tap. That covers the home-row mods,
// Space/Sym, R/Num and O/Num.
//
// QMK calls get_flow_tap_term() in preference to is_flow_tap_key() when a
// keymap defines both, and its default is the only caller of the latter. This
// keymap defines neither otherwise, so this is the single override.
//
// A different term for this one case would go here, as a second return value;
// today both cases share FLOW_TAP_TERM.
#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
uint16_t get_flow_tap_term(uint16_t keycode, keyrecord_t *record, uint16_t prev_keycode) {
    if (is_flow_tap_key(keycode) && (is_flow_tap_key(prev_keycode) || hd_is_adaptive_key(prev_keycode))) {
        return FLOW_TAP_TERM;
    }
    return 0;
}
#endif

// -----------------------------------------------------------------------------
// NAV: Reverse Repeat
// -----------------------------------------------------------------------------
// NAV + More sends the opposite of the last command, once per tap. Nine pairs,
// and nothing else:
//
//   Left / Right     Ctrl+Left / Ctrl+Right     Home / End     Ctrl+Home / Ctrl+End
//   Up / Down        Ctrl+Up / Ctrl+Down        PgUp / PgDn
//   F3 / Shift+F3    Ctrl+Tab / Ctrl+Shift+Tab
//
// The first seven keep whatever Shift the command had, so a selection is
// walked back as a selection. The last two ARE a Shift apart, so Reverse
// toggles it.
//
// There is no second history. Reverse reads the memory Repeat replays --
// hd_repeat_last and the mods that were down with it -- so the two cannot
// disagree about what "the command" was. It never writes to that memory, so
// Repeat still goes the original way however often Reverse is tapped, and
// Reverse twice is two steps the same way. The memory holds the mods of the
// press, which is why a selection survives Shift being let go, and why WORD_L
// and a held Ctrl with Left are one and the same command here.
//
// hd_rev_ok is the only state: "what Repeat holds is one of the nine, and
// nothing has happened since". Repeat's memory alone would not do. It is
// blanked by the keys Repeat has no use for (F5, Esc, Enter), but it outlives
// presses that Reverse must not reach back past -- Caps Word, a tapped Lang,
// an adaptive key with nothing to do -- and it is also written by what the
// Alt Repeat of the QWERTY route sends, which nobody pressed. So every press
// closes hd_rev_ok except the ones that are not actions: a modifier, a layer
// hold, Repeat, and Reverse itself. Releases never count.
static bool hd_rev_ok = false;

// The four modifiers with left and right folded together, as the left-hand
// MOD_BIT()s -- which is also how the low four bits inside C() and S() are
// laid out.
#define HD_CTRL  MOD_BIT(KC_LCTL)
#define HD_SHIFT MOD_BIT(KC_LSFT)

static uint8_t hd_fold_mods(uint8_t mods) {
    return (mods | (mods >> 4)) & 0x0F;
}

typedef struct {
    uint8_t key;       // the command's key
    uint8_t opposite;  // the key Reverse sends for it
    uint8_t needs;     // modifiers the command must have
    uint8_t allows;    // modifiers it may have besides
    bool    flip;      // the pair is a Shift apart: Reverse toggles Shift
} hd_rev_pair_t;

// Exhaustive. A command with Alt or Gui, or with a modifier its row does not
// allow (Ctrl+PgUp, Alt+Left, plain Tab), has no reverse.
static const hd_rev_pair_t hd_rev_pairs[] = {
    {KC_LEFT, KC_RGHT, 0,       HD_CTRL | HD_SHIFT, false},
    {KC_RGHT, KC_LEFT, 0,       HD_CTRL | HD_SHIFT, false},
    {KC_UP,   KC_DOWN, 0,       HD_CTRL | HD_SHIFT, false},
    {KC_DOWN, KC_UP,   0,       HD_CTRL | HD_SHIFT, false},
    {KC_HOME, KC_END,  0,       HD_CTRL | HD_SHIFT, false},
    {KC_END,  KC_HOME, 0,       HD_CTRL | HD_SHIFT, false},
    {KC_PGUP, KC_PGDN, 0,       HD_SHIFT,           false},
    {KC_PGDN, KC_PGUP, 0,       HD_SHIFT,           false},
    {KC_F3,   KC_F3,   0,       HD_SHIFT,           true},
    {KC_TAB,  KC_TAB,  HD_CTRL, HD_SHIFT,           true},
};

// The opposite of what Repeat would replay: its key, and the modifiers that
// go with it. False when there is none.
static bool hd_rev_target(uint8_t *key, uint8_t *mods) {
    if (hd_repeat_seq != NULL || hd_repeat_last == KC_NO) {
        return false;
    }

    uint16_t kc   = hd_repeat_last;
    uint8_t  held = hd_fold_mods(hd_repeat_mods);
    if (IS_QK_MODS(kc)) {
        held |= QK_MODS_GET_MODS(kc) & 0x0F;
        kc = QK_MODS_GET_BASIC_KEYCODE(kc);
    }

    for (uint8_t i = 0; i < ARRAY_SIZE(hd_rev_pairs); i++) {
        const hd_rev_pair_t *pair = &hd_rev_pairs[i];
        if (kc == pair->key && (held & pair->needs) == pair->needs && !(held & ~(pair->needs | pair->allows))) {
            *key  = pair->opposite;
            *mods = pair->flip ? (held ^ HD_SHIFT) : held;
            return true;
        }
    }
    return false;
}

// Presses that are not actions, and so leave a reversible command standing.
static bool hd_rev_keeps(uint16_t keycode, keyrecord_t *record) {
    if (keycode == REP_NAV || keycode == NAV_REV) {
        return true;  // Repeat, or the hold that opens _NAV; Reverse itself
    }
    switch (keycode) {
        case KC_LCTL ... KC_RGUI:
        case QK_MOMENTARY ... QK_MOMENTARY_MAX:
            return true;
        case QK_MOD_TAP ... QK_MOD_TAP_MAX:
        case QK_LAYER_TAP ... QK_LAYER_TAP_MAX:
            return record->tap.count == 0;  // held: a modifier, or a layer
    }
    return false;
}

// The same question for Repeat's own memory: is this press an action? If it
// is and Repeat cannot replay it, the memory is blanked, so that Repeat never
// reaches back past it. Delete, Enter, Repeat used to delete again.
//
// Not actions, besides the ones above: Caps Word, which is a kind of Shift; a
// one-shot layer (the tapped Lang), which is a layer waiting for its key; and
// the adaptive keys, which write the memory themselves when they type
// something and have done nothing when they do not.
//
// Nor the two keys of the Mouse layer that are not pointer, wheel or button:
// its toggle, which is a layer, and its precision thumb, which is a speed.
// A visit to Mouse in which nothing is moved, scrolled or clicked therefore
// leaves Repeat what it had. (Until MOUSE v1.1 the toggle counted, and
// getting into Mouse was enough to blank the memory.) Like Caps Word and the
// tapped Lang they do close Reverse Repeat: hd_rev_keeps does not know them.
//
// Everything else counts, also what sends nothing to the host: the
// default-layer switch, a dead position. A key added to a layer later is
// therefore safe without being listed anywhere: it is remembered if
// hd_repeat_normalize_key knows it, and makes Repeat silent if not.
static bool hd_repeat_keeps(uint16_t keycode, keyrecord_t *record) {
    if (hd_rev_keeps(keycode, record) || hd_is_adaptive_key(keycode)) {
        return true;
    }
    switch (keycode) {
        case CW_TOGG:
        case QK_ONE_SHOT_LAYER ... QK_ONE_SHOT_LAYER_MAX:
        case MOUSE_TG:
        case MS_ACL0:
            return true;
    }
    return false;
}

static void hd_do_reverse(void) {
    uint8_t key;
    uint8_t want;
    if (!hd_rev_ok || !hd_rev_target(&key, &want)) {
        return;
    }

    // A modifier that is down and is no part of the chord would make it some
    // other command, and a held modifier is not ours to release. Send nothing;
    // the command stays reversible for when the modifier has been let go.
    const uint8_t mods = get_mods();
    if (hd_fold_mods(mods | get_oneshot_mods()) & ~want) {
        return;
    }

    // What is held stays held. Only what is missing is added, around the tap.
    set_mods(mods | want);
    send_keyboard_report();
    tap_code(key);
    set_mods(mods);
    send_keyboard_report();
}

// -----------------------------------------------------------------------------
// NAV: the window switcher
// -----------------------------------------------------------------------------
// NAV + F presses Alt and taps Tab, and the Alt then stays down for as long as
// NAV does. K and V -- Tab and Shift+Tab, which is what they are on _NAV
// anyway -- step forward and back through the host's switcher, F steps forward
// again, and letting NAV go lets the Alt go, which is what commits the choice.
// No timer.
//
// The Alt is a WEAK mod, and that is the whole design. QMK keeps weak mods
// apart from the real ones that a held key registers, so:
//
//   - ending the switcher can only take away its own Alt. An Alt that is held
//     on a key lives in the real mods and is never touched;
//   - nothing that reads get_mods() -- Repeat's memory, the adaptive keys, the
//     conflict check of Reverse -- ever sees it.
//
// The price: QMK clears the weak mods behind our back, without sending a
// report -- action_exec() on every physical press (quantum/action.c), and the
// chord code after every key it has held back and hands over late
// (dump_key_buffer in process_combo.c). So the rule is kept from both ends.
//
// pre_process_record_user() below is the first thing QMK calls for a key
// event, at the moment it happens:
//
//   - a step, or the release of any key, puts the Alt straight back, and the
//     host never sees it lifted;
//   - every OTHER press ends the switcher, deliberately and with a report of
//     its own, so the Alt is up before that key does anything -- even a
//     tap-hold key that QMK will not resolve for another 250 ms.
//
// process_record_user() is where the key is acted on, which can be later: a
// press made while QMK was still deciding whether the Nav thumb is a hold
// waits in a queue, and went past the first stop before F had started
// anything. So the same rule is applied there again: a step gets its Alt, any
// other press ends the switcher before it is processed.
//
// A modifier is such a press: Ctrl then K is Ctrl+Tab, not Ctrl+Alt+Tab.
//
// Starting the switcher FORGETS the last command. What Repeat held was meant
// for the window being left, and a stray tap of the thumb in the next one
// would replay an edit or a paste there. So the first F blanks Repeat's
// memory (key and Compose character), which leaves Reverse Repeat without a
// target as well, closes hd_rev_ok, and blanks QMK's own last key, which the
// Alt Repeat of the QWERTY route reads. All three stay silent until a new
// command is pressed.
//
// Nothing can put the old command back. Switcher presses stay out of both
// histories: Repeat's, because they return before the tracking at the bottom
// of process_record_user, and QMK's own (remember_last_key_user). Key releases
// never write to either. Any other press ends the switcher and is a new
// command in its own right.
static bool hd_switching = false;

static bool hd_is_switch_key(uint16_t keycode) {
    return keycode == NAV_WIN || keycode == KC_TAB || keycode == S_TAB;
}

static void hd_switch_step(void) {
    if (!hd_switching) {
        hd_switching = true;
        hd_repeat_forget();
        hd_rev_ok = false;
        set_last_keycode(KC_NO);
    }
    add_weak_mods(MOD_BIT(KC_LALT));
    send_keyboard_report();  // the Alt goes down on its own, before the Tab
    tap_code(KC_TAB);
}

static void hd_switch_end(void) {
    if (!hd_switching) {
        return;
    }
    hd_switching = false;

    // Tab up before Alt up, as a hand does it. A step key that is still down
    // would otherwise go on auto-repeating as a bare Tab, into the window that
    // has just been switched to.
    unregister_code(KC_TAB);
    del_weak_mods(MOD_BIT(KC_LALT));
    send_keyboard_report();
}

// -----------------------------------------------------------------------------
// SYS: the lock, and Boot
// -----------------------------------------------------------------------------
// Sys is a held layer: either extra-column home key, for as long as it is
// down. The lock keeps that same layer on with nothing held, for a run of
// commands -- volume, then brightness, then the next track.
//
//   on    hold Space until Sym is on, tap Arcane, let Space go
//   off   tap Arcane
//
// Both taps are swallowed: Arcane does nothing else with them.
//
// The gesture has to be one nobody types by accident, so it is narrow:
//
//   - The hold has SETTLED. Arcane goes down at least TAPPING_TERM after
//     Space did, which is QMK's own line for "this key arrived after the hold
//     was decided" (action_tapping.c). An Arcane rolled over a Space, or
//     tapped inside one that Permissive Hold then makes a hold, arrived
//     before that line and never locks, however QMK settles the Space.
//   - The hold is FRESH. Arcane is the first key pressed since it settled:
//     "Space-hold, @, Arcane" is still the euro sign.
//   - Nothing else is going on. Vibranium is the default layer, no other
//     layer is on -- so not Mouse, not a tapped Lang, not a Sys key held --
//     no modifier is down, and the hands are not swapped.
//
// One layer, one map: locked, every key does what it does with a Sys key
// held. Except Boot.
//
// Boot wants a Sys KEY down. hd_sys_held follows the two keys and nothing
// else: it says whether the layer would be on WITHOUT the lock. QMK's
// momentary layer keeps no count -- of two Sys keys held, letting either go
// ends it -- and hd_sys_held copies exactly that. So the lock adds no way of
// reaching Boot that was not there before, and letting a Sys key go always
// disarms it. By the lock alone both Boot keys are dead positions.
//
// The lock ends when Arcane is tapped, when a default layer is selected
// (Sys + M, Sys + G), when the Mouse layer comes on, and when the keyboard
// wakes up. It is never stored: after power-up there is none.
//
// The layer bit is kept in ONE place, layer_state_set_user() below: while the
// lock is on, no change of layers can take _SYS away. That is why a Sys key
// pressed and let go under the lock leaves it on, and why QMK's own MO()
// needs no replacing.
static bool     hd_sys_held  = false;  // the layer would be on by its keys alone
static bool     hd_sym_fresh = false;  // Space is held as Sym, and nothing pressed since
static uint16_t hd_sym_time  = 0;      // when that Space went down

static void hd_sys_lock(bool on) {
    if (hd_sys_locked == on) {
        return;
    }
    hd_sys_locked = on;
    if (on) {
        layer_on(_SYS);
    } else if (!hd_sys_held) {
        layer_off(_SYS);
    }
    hd_lock_light();
}

// "Nothing else is going on", asked when Space settles as a hold -- before
// QMK switches _SYM on, so a clean start is no layer at all.
static bool hd_sys_lock_allowed(void) {
#ifdef SWAP_HANDS_ENABLE
    if (is_swap_hands_on()) {
        return false;
    }
#endif
    return layer_state == 0 && get_highest_layer(default_layer_state) == _BASE && !(get_mods() | get_oneshot_mods());
}

layer_state_t layer_state_set_user(layer_state_t state) {
    // However _NAV was entered -- the Repeat thumb, or either Nav key of the
    // QWERTY layer -- leaving it is what commits the window switch.
    if (!layer_state_cmp(state, _NAV)) {
        hd_switch_end();
    }

    // The Sys lock. Mouse coming on ends it; until then it holds _SYS on
    // through every change of layers, a Sys key being let go included.
    if (hd_sys_locked) {
        if (layer_state_cmp(state, _MOUSE)) {
            hd_sys_locked = false;
            if (!hd_sys_held) {
                state &= ~((layer_state_t)1 << _SYS);
            }
            hd_lock_light();
        } else {
            state |= (layer_state_t)1 << _SYS;
        }
    }
    return state;
}

// -----------------------------------------------------------------------------
// MOUSE: the second way in
// -----------------------------------------------------------------------------
// Sys + J opens the Mouse layer from either default layer. From Vibranium
// there is a second way, on the two inner thumbs:
//
//   hold Repeat until Nav is on, tap R, let Repeat go
//
// The tap is swallowed -- no r -- and Mouse is on, at its ordinary speed. J
// leaves it, as always. The thumb that is still down is still the Nav hold
// until it comes up; only a fresh press of it is the precision thumb.
//
// It takes the place of one thing: an r typed as the very first key of a
// fresh Nav hold. Like the Sys lock it is narrow on purpose:
//
//   - Nav had SETTLED. R goes down at least TAPPING_TERM after the thumb did
//     (QMK's own line, action_tapping.c). An R rolled over the thumb, or
//     tapped inside a short hold that Permissive Hold then makes Nav, came
//     before that line and is an r.
//   - The hold is FRESH and the R is a clean tap. QMK only knows R for a tap
//     when it comes up, so "first key" is watched until then: no other key
//     goes down between the thumb settling and R being let go, and the thumb
//     itself is still down at that moment. Nav let go first, and R is an r.
//   - Nothing else is going on. Vibranium is the default layer, no other
//     layer is on -- Sym, Num, a tapped Lang, Sys held or locked -- no
//     modifier is down, and the hands are not swapped.
//
// R held is the Num hold as before, with Nav or without. R after an arrow, R
// with a modifier, R that ends the window switcher: each an r.
//
// The conditions are the Sys lock's. They are written out again here and not
// shared, so that either trial can be taken out without the other.
static bool     hd_nav_fresh = false;  // Repeat is held as Nav, and nothing pressed since
static uint16_t hd_nav_time  = 0;      // when that thumb went down

static bool hd_mouse_entry_allowed(void) {
#ifdef SWAP_HANDS_ENABLE
    if (is_swap_hands_on()) {
        return false;
    }
#endif
    return layer_state == 0 && get_highest_layer(default_layer_state) == _BASE && !(get_mods() | get_oneshot_mods());
}

// Every key event, at the moment it happens: before tap-hold resolution, and
// including the presses process_record_user never sees because QMK takes them
// first (the QWERTY Alt Repeat with nothing to alternate).
bool pre_process_record_user(uint16_t keycode, keyrecord_t *record) {
    // The second way into Mouse. A fresh Nav hold stops being fresh the
    // moment any key but R goes down, or the Nav thumb comes up -- seen here,
    // at once, also while an R is down and QMK has yet to say what it is.
    // (Today QMK happens to act on that thumb's release at once as well,
    // because _NAV has Alt Repeat beneath it; were that position transparent,
    // QMK would hold the release back until the R is settled, and this line
    // would be the only thing that sees it in time.)
    if (hd_nav_fresh && (record->event.pressed ? keycode != R_NUM : keycode == REP_NAV)) {
        hd_nav_fresh = false;
    }

    if (hd_switching) {
        if (record->event.pressed && !hd_is_switch_key(keycode)) {
            hd_switch_end();
        } else {
            // A step going down, or any key coming up: whatever report follows
            // must still carry the Alt.
            add_weak_mods(MOD_BIT(KC_LALT));
        }
    }
    return true;
}

// -----------------------------------------------------------------------------
// Repeat / Alt Repeat tuning
// -----------------------------------------------------------------------------
// QK_AREP is on the right inner thumb of _NAV and nowhere else. From the base
// layer that thumb is the key holding _NAV, so it cannot be pressed; the key
// is reachable only on the QWERTY route, where _NAV is opened from a separate
// key and a transparent thumb would expose Fn. It is QMK's own Alt Repeat,
// with QMK's own history and its generic alternates. Reverse Repeat above is
// a different key with a different memory, and the two are kept apart: what
// Alt Repeat sends never becomes a command Reverse will reverse.

uint16_t get_alt_repeat_key_keycode_user(uint16_t keycode, uint8_t mods) {
    bool shifted = mods & MOD_MASK_SHIFT;

    if ((mods & MOD_MASK_CTRL) && keycode == KC_TAB) {
        return shifted ? C(KC_TAB) : C(S(KC_TAB));
    }

    if ((mods & MOD_MASK_ALT) && keycode == KC_TAB) {
        return shifted ? A(KC_TAB) : A(S(KC_TAB));
    }

    if ((mods & MOD_MASK_CTRL) && keycode == KC_Z) {
        return C(S(KC_Z));
    }

    return KC_TRNS;
}

bool remember_last_key_user(uint16_t keycode, keyrecord_t *record, uint8_t *remembered_mods) {
    switch (keycode) {
        case REP_NAV:
        case HD_MAGIC:
        case HD_MORE:
        case HD_ARCANE:
        case NAV_WIN:
        case NAV_REV:
        case QK_BOOT:
        case MS_ACL0:  // the precision thumb of Mouse: nothing to repeat
            return false;
    }
    // The steps of the window switcher. QMK asks this before
    // process_record_user sees the press, so hd_switching still says whether
    // this Tab is one.
    if (hd_switching && hd_is_switch_key(keycode)) {
        return false;
    }
    return true;
}

// -----------------------------------------------------------------------------
// Main key processing
// -----------------------------------------------------------------------------

bool process_record_user(uint16_t keycode, keyrecord_t *record) {
    // Every custom keycode below returns false, which skips
    // process_record_handler -- and that is also where QMK retires a one-shot
    // layer once another key is pressed. Retire it here instead, or a tapped
    // Lang stays armed through the character it was meant to produce and the
    // next keystroke comes off the wrong layer. The call is idempotent and
    // does nothing when no one-shot layer is active, so the range check only
    // needs to exclude OSL itself.
    if (record->event.pressed && keycode >= SAFE_RANGE && keycode < XC_LAST) {
        clear_oneshot_layer_state(ONESHOT_OTHER_KEY_PRESSED);
    }

    // The Sys lock: is this the Arcane that makes it? Only as the first press
    // after a Space hold that had settled before this key went down. Every
    // press ends "fresh", this one too; the hold itself sets it, below.
    bool sys_lock_tap = false;
    if (record->event.pressed) {
        sys_lock_tap = hd_sym_fresh && keycode == HD_ARCANE && TIMER_DIFF_16(record->event.time, hd_sym_time) >= TAPPING_TERM;
        hd_sym_fresh = false;
    }

    // Invariant 3 of the adaptive keys: any other press closes the context,
    // before anything below gets a chance to arm a new one. Doing it here, in
    // one place, is what makes a stale trigger impossible -- Backspace, an
    // arrow, a layer hold or a modifier never reaches the tracking at the
    // bottom of this function, and used to leave the old trigger live.
    if (record->event.pressed && !hd_is_adaptive_key(keycode)) {
        hd_ctx_clear();
    }

    // The second way into Mouse: is this the R that opens it? Only a TAP of
    // R, as the first press since a Nav hold that had settled before R went
    // down. Every press ends "fresh", this one too; the hold sets it, below.
    bool mouse_entry_tap = false;
    if (record->event.pressed) {
        mouse_entry_tap = hd_nav_fresh && keycode == R_NUM && record->tap.count > 0 && TIMER_DIFF_16(record->event.time, hd_nav_time) >= TAPPING_TERM;
        hd_nav_fresh    = false;
    }

    // The window switcher, second stop (the first is pre_process_record_user).
    // A press that was waiting in QMK's queue when F started the switcher has
    // not been past the first one with the switcher on: end it now, so that
    // its Alt is up before this key does anything.
    if (hd_switching && record->event.pressed && !hd_is_switch_key(keycode)) {
        hd_switch_end();
    }

    // Reverse Repeat: any action closes it. A command that can be reversed
    // opens it again at the bottom of this function.
    if (record->event.pressed && !hd_rev_keeps(keycode, record)) {
        hd_rev_ok = false;
    }

    // Repeat: any action blanks its memory. A key it can replay is written
    // back below -- by the tracking at the bottom, or by the key's own case
    // in the switch -- so only the keys it cannot replay leave it empty.
    if (record->event.pressed && !hd_repeat_keeps(keycode, record) && !mouse_entry_tap) {
        hd_repeat_forget();
    }

    switch (keycode) {
        case REP_NAV:
            // REP_NAV = LT(_NAV, KC_F24). The tap side must never reach QMK.
            // Returning true on the press let process_action register KC_F24 --
            // a real basic keycode, so it entered the HID report -- and the
            // release then returned false, skipping the matching
            // unregister_code. F24 stayed latched FOREVER, after every single
            // Repeat tap, permanently burning one of six boot-protocol rollover
            // slots (there is no NKRO here) and putting a phantom key in every
            // later report.
            //
            // The old `case KC_F24:` arm below this was dead code:
            // process_record_quantum resolves the keycode with
            // get_record_keycode(), which only yields the tap keycode for
            // combo- and repeat-synthesised records, never a matrix event. So
            // process_record_user always saw REP_NAV, and the
            // hd_rep_nav_repeat_sent double-fire guard guarded nothing.
            //
            // Hold side still returns true, because QMK drives layer_on/off.
            if (record->tap.count) {
                if (record->event.pressed) {
                    hd_do_repeat();
                }
                return false;
            }
            // The hold going down, or coming up again. One that begins with
            // nothing else going on is "fresh" for the second way into Mouse.
            hd_nav_fresh = record->event.pressed && hd_mouse_entry_allowed();
            hd_nav_time  = record->event.time;
            return true;

        case HD_MAGIC:
            if (record->event.pressed) {
                hd_adaptive(HD_ON_MAGIC);
            }
            return false;

        case HD_MORE:
            if (record->event.pressed) {
                hd_adaptive(HD_ON_MORE);
            }
            return false;

        case HD_ARCANE:
            if (record->event.pressed) {
                if (hd_sys_locked || sys_lock_tap) {
                    // The Sys lock, off or on. The tap is swallowed; like an
                    // Arcane with nothing to act on, it spends the context.
                    hd_sys_lock(!hd_sys_locked);
                    hd_ctx_clear();
                } else {
                    hd_adaptive(HD_ON_ARCANE);
                }
            }
            return false;

        // The three keys the Sys lock watches. None of them is changed: they
        // break out to the tracking below and QMK does the rest.
        case SPC_SYM:
            // Its hold side going down, or coming up again.
            if (record->tap.count == 0) {
                hd_sym_fresh = record->event.pressed && hd_sys_lock_allowed();
                hd_sym_time  = record->event.time;
            }
            break;

        case SYS:
            hd_sys_held = record->event.pressed;
            break;

        case QK_BOOT:
            // Only with a Sys key down. By the lock alone: a dead position.
            if (!hd_sys_held) {
                return false;
            }
            break;

        case VIBRA:
        case QWERTY:
            // Selecting a default layer ends the Sys lock: whichever layer,
            // and also when it is the one already in use. QMK switches when
            // the key is let go, so that is when the lock goes.
            //
            // Done here and not in default_layer_state_set_user(): QMK's
            // header declares that hook weak, which makes a definition in
            // this file weak as well, and the linker is then free to keep
            // QMK's empty one. In the test build it does.
            if (!record->event.pressed) {
                hd_sys_lock(false);
            }
            break;

        // Both end Caps Word, as the keys they stand for would: a movement
        // or a window switch is not part of the word. They have to do it
        // themselves for the same reason the punctuation keys below do --
        // returning false skips process_caps_word.
        case NAV_WIN:
            if (record->event.pressed) {
                caps_word_off();
                hd_switch_step();
            }
            return false;

        case NAV_REV:
            if (record->event.pressed) {
                caps_word_off();
                hd_do_reverse();
            }
            return false;

        case KC_TAB:
        case S_TAB:
            // K and V on _NAV, and the Tab of the extra column. Outside the
            // switcher they are ordinary keys and fall through to the tracking
            // below. Inside it they are its steps: the Alt is put back in case
            // QMK cleared it since pre_process_record_user, QMK sends the Tab,
            // and nothing is remembered.
            if (hd_switching && record->event.pressed) {
                add_weak_mods(MOD_BIT(KC_LALT));
                return true;
            }
            break;

        case R_NUM:
            // The second way into Mouse. The tap's press is swallowed: no r
            // is registered. Its release is left to QMK, which retires a key
            // that was never down and so sends nothing -- no state is kept
            // here for it. Like the Mouse toggle the tap is no action for
            // Repeat (the check above). Every other R -- held for Num, or a
            // tap that is not this one -- breaks out to the tracking below,
            // untouched.
            if (mouse_entry_tap) {
                layer_on(_MOUSE);
                return false;
            }
            break;

        // Language layer. These emit a character outright rather than
        // replacing a trigger, so unlike Arcane there is no backspace.
        case XC_AACU ... XC_MDOT:
            if (record->event.pressed) {
                // Remembered for Repeat like every other Compose character,
                // in the case it is sent in. Without this Repeat replayed
                // whatever came before Lang: a Delete, a paste. Nothing is
                // armed: a character from here is no starter for the adaptive
                // keys, and Reverse has no opposite for it.
                const hd_compose_seq_t *seq   = HD_SEQ(keycode);
                const bool              upper = hd_shifted() || is_caps_word_on();
                hd_compose_send(seq, upper);
                hd_repeat_remember_seq(seq, upper);
            }
            return false;

        case SEL_WORD:
            if (record->event.pressed) {
                tap_code16(SELW_R);
            }
            return false;

        case SEL_LINE:
            if (record->event.pressed) {
                tap_code(KC_HOME);
                tap_code16(S(KC_END));
            }
            return false;

        case KILL_LINE:
            if (record->event.pressed) {
                tap_code16(S(KC_END));
                tap_code(KC_DEL);
            }
            return false;

        case P_DOT_SLSH:
            if (record->event.pressed) {
                // Punctuation ends Caps Word. QMK's default
                // caps_word_press_user() would do that, but this key returns
                // false and so never reaches process_caps_word -- Caps Word
                // stayed stuck on past the end of the word, with no idle
                // timeout configured to rescue it.
                caps_word_off();
                uint16_t out = hd_shifted() ? KC_SLSH : KC_DOT;
                tap_code16_without_user_shift(out);
                hd_arm(out);
                hd_repeat_remember_chosen(out);
            }
            return false;

        case P_COMM_QUES:
            if (record->event.pressed) {
                // Punctuation ends Caps Word. QMK's default
                // caps_word_press_user() would do that, but this key returns
                // false and so never reaches process_caps_word -- Caps Word
                // stayed stuck on past the end of the word, with no idle
                // timeout configured to rescue it.
                caps_word_off();
                uint16_t out = hd_shifted() ? S(KC_SLSH) : KC_COMM;
                tap_code16_without_user_shift(out);
                hd_arm(out);
                hd_repeat_remember_chosen(out);
            }
            return false;

        case P_QUOT_DQUO:
            if (record->event.pressed) {
                // Punctuation ends Caps Word. QMK's default
                // caps_word_press_user() would do that, but this key returns
                // false and so never reaches process_caps_word -- Caps Word
                // stayed stuck on past the end of the word, with no idle
                // timeout configured to rescue it.
                caps_word_off();
                uint16_t out = hd_shifted() ? S(KC_QUOT) : KC_QUOT;
                tap_code16_without_user_shift(out);
                hd_arm(out);
                hd_repeat_remember_chosen(out);
            }
            return false;

#if defined(MOUSEKEY_ENABLE) && !defined(MK_COMBINED)
        // The precision thumb of the Mouse layer: the right inner thumb,
        // held. The smallest step the pointer and the wheel have, 1, for as
        // long as it is down. No tap, no timer, no latch.
        //
        // QMK's own MS_ACL0 does this in its "combined" mode (MK_COMBINED),
        // and the design note asks for that mode. It is not used, because in
        // this QMK combined mode costs the ORDINARY scroll its acceleration:
        // there the wheel's ramp reads the pointer's repeat counter
        // (wheel_unit() in quantum/mousekey.c). A scroll held on its own
        // then stays at one notch every 80 ms instead of growing to eight,
        // and a scroll begun while the pointer is moving jumps to whatever
        // the pointer has reached. The note also says to leave ordinary
        // scrolling as it is.
        //
        // So the mode stays QMK's default, and this key gets combined mode's
        // result out of the default mode's own two lines: the acceleration
        // bit replaces the ramp by a quarter of the top speed, and with the
        // top speed at 0 that is 0, which QMK rounds up to its minimum of 1.
        // With the thumb up nothing differs from before. The top speeds are
        // put back from the configured values, not from a saved copy, so
        // there is nothing to lose track of.
        //
        // One more difference from the stock key. QMK sends a mouse report of
        // its own when MS_ACL0 goes down or comes up, and with a direction
        // held that report repeats the direction's first step -- 8, at the
        // very moment precision is asked for. Handled here, the thumb sends
        // nothing itself; it only changes the steps that follow.
        //
        // To try QMK's combined mode instead, define MK_COMBINED in config.h:
        // this case steps aside and MS_ACL0 is QMK's.
        case MS_ACL0:
            if (record->event.pressed) {
                mk_max_speed       = 0;
                mk_wheel_max_speed = 0;
                mousekey_on(MS_ACL0);
            } else {
                mousekey_off(MS_ACL0);
                mk_max_speed       = MOUSEKEY_MAX_SPEED;
                mk_wheel_max_speed = MOUSEKEY_WHEEL_MAX_SPEED;
            }
            return false;
#endif
    }

    // Arm the adaptive keys and remember the key for Repeat.
    //
    // Presses only. A tap-hold release must fall through untouched: returning
    // false from one skips process_record_handler, which is where QMK retires
    // the tap, and the letter then stays latched in the HID report.
    if (record->event.pressed) {
        // QMK delivers a tap-hold press once it is resolved, with
        // tap.count == 0 for a hold (quantum/action_tapping.c). A hold types
        // nothing, so it arms nothing: holding Space for _SYM and then
        // pressing Magic used to inject the word "the".
        if (hd_is_tap_hold(keycode) && record->tap.count == 0) {
            return true;
        }

        if (IS_COMBOEVENT(record->event)) {
            // A chord's output is a letter nobody pressed, so it is not a
            // starter: E+O gives v, and Magic must not turn that v into
            // "ion". The one exception is the q of T+K, which takes the same
            // u / ue suffixes as the q of k + Magic.
            if (keycode == KC_Q) {
                hd_arm(HD_AFTER_Q);
            }
        } else if (keycode != KC_Q) {
            // The plain q on _SYM is the slow path and arms nothing; only the
            // two text routes above do.
            hd_arm(hd_typed_starter(keycode));
        }

        const uint16_t repeatable = hd_repeat_normalize_key(keycode);
        hd_repeat_remember(repeatable);

        // Reverse Repeat opens on a key the user pressed themselves that is
        // now in Repeat's memory and is one of the nine. A key Repeat does
        // not remember changes nothing here: either it is a modifier or a
        // layer key, which leave the command standing, or it has already
        // closed hd_rev_ok at the top. What the Alt Repeat of the QWERTY
        // route sends arrives as a press too, with a repeat count; it is
        // remembered as before and reverses nothing.
        if (repeatable != KC_NO) {
            uint8_t key;
            uint8_t mods;
            hd_rev_ok = get_repeat_key_count() == 0 && hd_rev_target(&key, &mods);
        }
    }

    return true;
}
// Only _BASE, _NAV, _SYM, _SYS, _MOUSE, _QWERTY and _QFN carry ASCII art
// below; open layers.html in this folder for a drawn diagram of all nine
// layers, in physical column order.
//
// Reading the arrays: rows 0 and 1 run  L[pinky ring mid index inner extra]
// then R[extra inner index mid ring pinky];  row 2 drops the extra keys;
// thumbs run L[outer mid inner] then R[inner mid outer]. The right half is
// stored innermost-first, so its last entry is the right pinky.
const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {

    /*
     * Layer 0 — Vibranium-f + Vim/terminal-oriented base
     *
     *   X W M G J   ||   Enter   Esc    ./     ,?    '"
     *   S C N T K   ||   Magic    A      E      I     H
     *   F P L D V   ||   More     U    O/Num    Y     B
     *
     *   extra cols   Lang / Sys        ||   Tab / Sys
     *   thumbs       CapsWord Arcane R/Num  ||  Repeat/Nav Space/Sym Bspc
     *
     * The only r is the left inner thumb. More took the key that used to hold
     * a second one: it shared the right index with a, and ar/ra are common.
     *
     * Chords:
     * - JG -> Z,  TK -> Q  (then Magic -> qu, More -> que)
     * - right-hand same-finger vertical combos -> alternate homes for the
     *   costly left-hand letters:
     *       Esc+A -> K     A+U -> F
     *       ./+E  -> X     E+O -> V
     *       ,?+I  -> J     I+Y -> S
     */
    [_BASE] = LAYOUT_split_3x5_3_ex2(

        KC_X,    KC_W,    KC_M,    KC_G,    KC_J,    LANG,       KC_TAB,  KC_ENT,    KC_ESC,   P_DOT_SLSH,  P_COMM_QUES, P_QUOT_DQUO,
        HRM_S,   HRM_C,   HRM_N,   HRM_T,   KC_K,    SYS,        SYS,     HD_MAGIC,  HRM_A,    HRM_E,       HRM_I,       HRM_H,
        KC_F,    KC_P,    KC_L,    KC_D,    KC_V,                         HD_MORE,   KC_U,     O_NUM,       KC_Y,        KC_B,
                                   CW_TOGG, HD_ARCANE, R_NUM,    REP_NAV, SPC_SYM, KC_BSPC
    ),

    /*
     * Layer 1 — Nav/Edit          (hold Repeat, right inner thumb)     NAV v1
     *
     *   Cut   Undo  Copy  Paste Save    ||   PgUp     Home    ↑     End    Bspc
     *   Alt   Ctrl  Gui   Shift Tab     ||   PgDn      ←      ↓      →     Del
     *   Win   Find  ⇤Tab  Tab⇥  ⇧Tab    ||   Reverse  ←word  word→  ^Bspc  ^Del
     *
     *   extra cols and the other five thumbs: transparent
     *
     * - Copy and Paste are Ctrl+Insert and Shift+Insert.
     * - ⇤Tab and Tab⇥ are Ctrl+Shift+Tab and Ctrl+Tab.
     * - Win is the window switcher: Alt down, Tab, and the Alt stays down
     *   until Nav is let go. Tab steps on and ⇧Tab steps back meanwhile.
     * - Reverse sends the opposite of the last movement, for nine pairs only.
     * - The right inner thumb is the key holding this layer, so its entry
     *   here is only ever reached from QWERTY, whose Nav keys are elsewhere:
     *   there it stays Alt Repeat, as it was, instead of exposing Fn.
     */
    [_NAV] = LAYOUT_split_3x5_3_ex2(
        CUT,     UNDO,    COPY,    PASTE,   SAVE,    _______,     _______, KC_PGUP, KC_HOME, KC_UP,   KC_END,  KC_BSPC,
        KC_LALT, KC_LCTL, KC_LGUI, KC_LSFT, KC_TAB,  _______,     _______, KC_PGDN, KC_LEFT, KC_DOWN, KC_RGHT, KC_DEL,
        NAV_WIN, FIND,    PREVT,   NEXTT,   S_TAB,                         NAV_REV, WORD_L,  WORD_R,  C_BSPC,  C_DEL,
                                    _______, _______, _______,   QK_AREP, _______, _______
    ),

    /*
     * Layer 2 — Symbols          (hold Space, right middle thumb)
     *
     *   ! @ # $ %   ||   XXXX   q    |    \    z
     *   ^ & * + =   ||     !    (    {    [    <
     *   ~ - _ : ;   ||     `    )    }    ]    >
     *
     *   extra cols and all six thumbs: transparent
     *
     * Brackets are stacked in pairs: open on the home row, close directly
     * below it.  q and z are the slow path -- T+K and J+G are the fast one.
     *
     * The right inner home key is a second '!', on trial (SYM design v1): the
     * same literal as the one on X, for the other hand. It was a second minus;
     * the minus on P stays. On the base layer the key is still Magic, so with
     * Space let go "! Magic" is "!=" from one key.
     */
    [_SYM] = LAYOUT_split_3x5_3_ex2(
        S(KC_1),   S(KC_2),   S(KC_3),   S(KC_4),   S(KC_5),   _______,     _______, XXXXXXX,    KC_Q,    S(KC_BSLS), KC_BSLS,    KC_Z,
        S(KC_6),   S(KC_7),   S(KC_8),   S(KC_EQL), KC_EQL,    _______,     _______, S(KC_1),    S(KC_9),    S(KC_LBRC), KC_LBRC,    S(KC_COMM),
        S(KC_GRV), KC_MINS,   S(KC_MINS), S(KC_SCLN), KC_SCLN,                       KC_GRV,     S(KC_0),    S(KC_RBRC), KC_RBRC,    S(KC_DOT),
                                          _______, _______, _______,                      _______, _______, _______
    ),

    /*
     * Layer 3 — Numbers/Fn
     */
    [_NUM] = LAYOUT_split_3x5_3_ex2(
        KC_F1,   KC_F2,   KC_F3,   KC_F4,   KC_F5,   _______,     _______, KC_SLSH, KC_7,    KC_8,    KC_9,    KC_MINS,
        KC_F6,   KC_F7,   KC_F8,   KC_F9,   KC_F10,  _______,     _______, S(KC_8), KC_4,    KC_5,    KC_6,    S(KC_EQL),
        KC_F11,  KC_F12,  KC_F13,  KC_F14,  KC_F15,                          KC_DOT, KC_1,    KC_2,    KC_3,    KC_0,
                                      _______, _______, _______,     _______, _______, _______
    ),

    /*
     * Layer 4 — Language / Compose
     *
     *   —  —  ñ  ç  ß   ||   á  é  í  ó  ú
     *   —  —  ¿  ·  €   ||   à  è  ì  ò  ù
     *   —  —  ¡  —  —   ||   ä  ë  ï  ö  ü
     *
     * Shift gives the capital where one exists. Everything here is a
     * duplicate of what Arcane already reaches from the home row; the layer
     * is the explicit fallback for when you want a character without having
     * just typed its base letter.
     */
    [_LANG] = LAYOUT_split_3x5_3_ex2(
        _______, _______, XC_ENYE, XC_CCED, XC_ESZ,  _______,     _______, XC_AACU, XC_EACU, XC_IACU, XC_OACU, XC_UACU,
        _______, _______, XC_IQUE, XC_MDOT, XC_EURO, _______,     _______, XC_AGRV, XC_EGRV, XC_IGRV, XC_OGRV, XC_UGRV,
        _______, _______, XC_IEXC, _______, _______,                       XC_AUML, XC_EUML, XC_IUML, XC_OUML, XC_UUML,
                                      _______, _______, _______,     _______, _______, _______
    ),

    /*
     * Layer 5 — System            (hold Sys, either extra column home)    SYS v1
     *
     *   ----   ----   Vibra  QWERTY Mouse    ||   ----   ScrLk  Pause  ----   ----
     *   Mute   Vol-   Vol+   Bri-   Bri+     ||   ----   Prev   Play   Next   Stop
     *   Chords PrtSc  ----   NumLk  Compose  ||   ----   ----   ----   ----   ----
     *
     *   extra cols   Boot / the Sys key   ||   Boot / the Sys key
     *   all six thumbs: transparent
     *
     * ---- is a dead position: it sends nothing and blocks the key beneath it.
     *
     * Playback sits on the right home row under the four fingers, A E I H,
     * and Print Screen on P: with the right Sys key held that is the left
     * ring finger, away from Boot. Until SYS v1 playback began one key
     * further in, on Magic, and Print Screen was on Enter; both are dead now.
     * The Mouse layer covers Enter, Magic, A, E, I and H, so with Mouse on
     * and a Sys key held those move the pointer and P still is Print Screen.
     *
     * More was Hand Swap (SH_TOGG) until SYS v1 and is dead on trial. The
     * feature is still compiled in -- SWAP_HANDS_ENABLE in rules.mk -- and
     * only lacks a key: putting SH_TOGG back here is the whole undo.
     */
    [_SYS] = LAYOUT_split_3x5_3_ex2(
        XXXXXXX, XXXXXXX, VIBRA,   QWERTY,  MOUSE_TG, QK_BOOT,    QK_BOOT, XXXXXXX, KC_SCRL, KC_PAUS, XXXXXXX, XXXXXXX,
        KC_MUTE, KC_VOLD, KC_VOLU, KC_BRID, KC_BRIU, _______,     _______, XXXXXXX, KC_MPRV, KC_MPLY, KC_MNXT, KC_MSTP,
        CM_TOGG, KC_PSCR, XXXXXXX, KC_NUM,  COMPOSE,                        XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX, XXXXXXX,
                                      _______, _______, _______,     _______, _______, _______
    ),

    /*
     * Layer 6 — Mouse / scroll    (Sys + J; J leaves)                  MOUSE v1.1
     *
     *   ....   ....   ....   ....   Leave   ||   Wh↑    Wh←     ↑     Wh→    ....
     *   ....   ....   ....   ....   ....    ||   Wh↓     ←      ↓      →     Left
     *   ....   ....   ....   ....   ....    ||   ....   Left   Right  Middle ....
     *
     *   extra cols: transparent
     *   thumbs: Precise on the right inner one, the other five transparent
     *
     * .... is transparent: the key of the layer beneath, so the left hand
     * types and its home-row modifiers go with a click.
     *
     * Precise is the Repeat/Nav thumb, held: the pointer and the wheel move
     * by 1 for as long as it is down (see MS_ACL0 in process_record_user).
     * While this layer is on it replaces Repeat and Nav on that thumb, and
     * on QWERTY the Fn hold and Alt Repeat; they are back when it is left.
     *
     * The right hand is laid out like _NAV: the pointer where the arrows are,
     * the wheel where Page Up, Page Down, Home and End are. Until MOUSE v1.1
     * the pointer was one column further in (Magic A E I), with up and down
     * the other way round, and the wheel was Enter Esc Period over O.
     *
     * Left is there twice, and both are the same button (MS_BTN1). U is for
     * clicks. H is for a drag: with the pinky holding it, the other three
     * fingers reach every direction. QMK keeps no count of the two, so with
     * both down, letting either go releases the button.
     */
    [_MOUSE] = LAYOUT_split_3x5_3_ex2(
        _______, _______, _______, _______, MOUSE_TG, _______,      _______, MS_WHLU, MS_WHLL, MS_UP,   MS_WHLR, _______,
        _______, _______, _______, _______, _______, _______,      _______, MS_WHLD, MS_LEFT, MS_DOWN, MS_RGHT, MS_BTN1,
        _______, _______, _______, _______, _______,               _______, MS_BTN1, MS_BTN2, MS_BTN3, _______,
                                      _______, _______, _______,  MS_ACL0, _______, _______
    ),
    /*
     * Layer 1 — QWERTY, for a guest and as a fallback   (Sys + G; persistent)   QWERTY v2
     *
     *   Q W E R T   ||   Y U I O P
     *   A S D F G   ||   H J K L ;
     *   Z X C V B   ||   N M , . /
     *
     *   extra cols   Lang / Sys           ||   Nav / Sys
     *   thumbs       CapsWord  Lang  Nav  ||   Fn  Space  Bspc
     *
     * Sys + M -- the E of this layer -- goes back to Vibranium.
     *
     * Lang is there twice and is the same one-shot key both times; so is
     * Nav. Fn, the right inner thumb, holds _QFN below and does nothing
     * else: no tap, no toggle. With either Nav held that thumb is Alt Repeat
     * (_NAV has it), and with Mouse on it is Precise.
     *
     * Until QWERTY v2 the left middle thumb was a second Space and the right
     * inner thumb held _SYM, which this layer no longer reaches.
     *
     * The home row, held:   Alt Ctrl Gui Shift  .   ||   .  Shift Gui Ctrl Alt
     * Vibranium's modifiers on Vibranium's positions, with its timing; G and
     * H are plain. Shift has to be down BEFORE Fn or Lang: on those layers F
     * and J are other keys. Shift, then Fn, gives the bottom row's other
     * halves -- ~ _ + { } | " on C V B N M , . -- and Shift with ; , . / is
     * : < > ?
     */
    [_QWERTY] = LAYOUT_split_3x5_3_ex2(
        KC_Q,    KC_W,    KC_E,    KC_R,    KC_T,    LANG,        NAV,     KC_Y,    KC_U,    KC_I,    KC_O,    KC_P,
        QH_A,    QH_S,    QH_D,    QH_F,    KC_G,    SYS,         SYS,     KC_H,    QH_J,    QH_K,    QH_L,    QH_SCLN,
        KC_Z,    KC_X,    KC_C,    KC_V,    KC_B,                            KC_N,    KC_M,    KC_COMM, KC_DOT,  KC_SLSH,
                                      CW_TOGG,     LANG,    NAV,     QFN,    KC_SPC,  KC_BSPC
    ),

    /*
     * Layer 5 — Fn, of QWERTY only     (hold the right inner thumb)     QWERTY v2
     *
     *   1    2    3    4    5     ||   6    7    8    9    0
     *   !    @    #    $    %     ||   ^    &    *    (    )
     *   Esc  Tab  `    -    =     ||   [    ]    \    '    Enter
     *
     *   extra cols and all six thumbs: transparent
     *
     * What QWERTY's thirty letter keys cannot type. The digits are where a
     * full keyboard has them, and their shifted marks one row below: those
     * ten are typed outright and need no Shift. The bottom row holds the keys
     * a 40-key board has no room for.
     *
     * Enter is here and nowhere else on QWERTY.
     */
    [_QFN] = LAYOUT_split_3x5_3_ex2(
        KC_1,    KC_2,    KC_3,    KC_4,    KC_5,    _______,     _______, KC_6,    KC_7,    KC_8,    KC_9,    KC_0,
        S(KC_1), S(KC_2), S(KC_3), S(KC_4), S(KC_5), _______,     _______, S(KC_6), S(KC_7), S(KC_8), S(KC_9), S(KC_0),
        KC_ESC,  KC_TAB,  KC_GRV,  KC_MINS, KC_EQL,                        KC_LBRC, KC_RBRC, KC_BSLS, KC_QUOT, KC_ENT,
                                      _______, _______, _______,     _______, _______, _______
    )
};
