// Host-side simulator for the adaptive keys (Magic, More, Arcane) and Repeat.
//
// This compiles keymap.c ITSELF -- the same process_record_user() that goes on
// the board -- against a thin QMK stand-in, feeds it key events, and models
// what a US-layout host with compose:menu would end up displaying.
//
// What it is: a check of the keymap's own logic at the level of RESOLVED
// events. A token such as "t" means "QMK decided this was a tap of T".
//
// What it is not: a model of QMK's tap-hold or combo resolution, of real
// timing, of the HID report, or of the host. Whether a given finger roll
// resolves as a tap, whether T+K is recognised inside 55 ms, whether Compose
// arrives -- none of that is tested here. Those need the keyboard.
//
//   sim [--corrections FILE] REVIEW.tsv... [--additional OWN.tsv...]
//   sim --trace "y Magic a g a Magic"        show the text after every token
//
// Case files are "input<TAB>expected". Files before --additional are review
// material and are counted as unchanged or corrected; files after it are this
// repository's own cases. Nothing can be skipped: a line the runner cannot
// read stops the run.
//
// Every case runs in several variants that must all give the same text:
// settled taps and rolled taps (each key released only after the next one is
// pressed), and for cases with a Shift, Shift released straight after the
// letter and Shift held through the adaptive presses that follow.
//
// Tokens
//   x                    tap the key that types x
//   Shift+X              hold Shift, tap X          (also Shift+T+K, Shift+Comma)
//   Ctrl+x Alt+x Gui+x   a command: hold the modifier, tap x
//   A+B                  a chord of two base keys   (T+K, Esc+A, Period+E ...)
//   Space Period Comma Apostrophe Repeat Magic More Arcane CapsWord
//   Bspc Del Left Right Enter Esc Tab
//   Key(c)               the key that types c, on whichever layer has it
//   Hold(Shift|Ctrl|Alt|Gui|NAV|SYM|NUM)   press and release as a hold
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "keymap.c"

// ---------------------------------------------------------------------------
// The host: a line of text, a cursor, and xkb's Compose
// ---------------------------------------------------------------------------

#define TEXT_MAX 1024

static uint32_t host_text[TEXT_MAX];
static int      host_len;
static int      host_cursor;
static int      compose_state;  // 0 idle, 1 expecting first key, 2 expecting second
static uint32_t compose_first;
static char     violation[256];
static bool     inside_keymap;    // process_record_user() is running
static int      keymap_backspaces;  // Backspaces it has sent for this event

static void violate(const char *what) {
    if (violation[0] == '\0') {
        snprintf(violation, sizeof violation, "%s", what);
    }
}

static void host_insert(uint32_t cp) {
    if (host_len >= TEXT_MAX) {
        violate("text overflow");
        return;
    }
    memmove(&host_text[host_cursor + 1], &host_text[host_cursor], (size_t)(host_len - host_cursor) * sizeof host_text[0]);
    host_text[host_cursor++] = cp;
    host_len++;
}

static uint32_t us_char(uint8_t kc, bool shift) {
    static const char digits[]   = "1234567890";
    static const char shifted[]  = "!@#$%^&*()";
    static const char punct[]    = "-=[]\\\0;'`,./";  // KC_MINS .. KC_SLSH, hole at KC_NUHS
    static const char punct_s[]  = "_+{}|\0:\"~<>?";
    if (kc >= KC_A && kc <= KC_Z) {
        return (uint32_t)((shift ? 'A' : 'a') + (kc - KC_A));
    }
    if (kc >= KC_1 && kc <= KC_0) {
        return (uint32_t)(shift ? shifted[kc - KC_1] : digits[kc - KC_1]);
    }
    if (kc >= KC_MINS && kc <= KC_SLSH) {
        return (uint32_t)(shift ? punct_s[kc - KC_MINS] : punct[kc - KC_MINS]);
    }
    switch (kc) {
        case KC_SPC: return ' ';
        case KC_ENT: return '\n';
        case KC_TAB: return '\t';
    }
    return 0;
}

static uint32_t compose_resolve(uint32_t a, uint32_t b) {
    static const char     vowels[] = "aeiouAEIOU";
    static const uint32_t acute[]  = {0xE1, 0xE9, 0xED, 0xF3, 0xFA, 0xC1, 0xC9, 0xCD, 0xD3, 0xDA};
    static const uint32_t grave[]  = {0xE0, 0xE8, 0xEC, 0xF2, 0xF9, 0xC0, 0xC8, 0xCC, 0xD2, 0xD9};
    static const uint32_t uml[]    = {0xE4, 0xEB, 0xEF, 0xF6, 0xFC, 0xC4, 0xCB, 0xCF, 0xD6, 0xDC};
    const char           *v        = (b < 128 && b != 0) ? strchr(vowels, (int)b) : NULL;
    if (v != NULL) {
        if (a == '\'') return acute[v - vowels];
        if (a == '`') return grave[v - vowels];
        if (a == '"') return uml[v - vowels];
    }
    if (a == '~' && b == 'n') return 0xF1;
    if (a == '~' && b == 'N') return 0xD1;
    if (a == ',' && b == 'c') return 0xE7;
    if (a == ',' && b == 'C') return 0xC7;
    if (a == 's' && b == 's') return 0xDF;
    if (a == 'S' && b == 'S') return 0x1E9E;
    if (a == '!' && b == '!') return 0xA1;
    if (a == '?' && b == '?') return 0xBF;
    if (a == 'c' && b == '=') return 0x20AC;
    if (a == '.' && b == '-') return 0xB7;
    return 0;
}

// One key tap arriving at the host with these modifiers down.
static void host_tap(uint8_t kc, uint8_t mods) {
    const bool shift   = (mods & MOD_MASK_SHIFT) != 0;
    const bool command = (mods & MOD_MASK_CAG) != 0;

    if (kc == KC_APP) {
        if (mods != 0) violate("Compose key sent with a modifier held");
        if (compose_state != 0) violate("Compose key sent inside a Compose sequence");
        compose_state = 1;
        return;
    }

    if (compose_state != 0) {
        uint32_t ch = us_char(kc, shift);
        if (command || ch == 0) {
            violate("Compose sequence broken by a non-character key");
            compose_state = 0;
            return;
        }
        if (compose_state == 1) {
            compose_first = ch;
            compose_state = 2;
            return;
        }
        compose_state   = 0;
        uint32_t result = compose_resolve(compose_first, ch);
        if (result == 0) {
            violate("Compose sequence matches nothing");
            host_insert(compose_first);
            host_insert(ch);
        } else {
            host_insert(result);
        }
        return;
    }

    if (kc == KC_BSPC) {
        if (inside_keymap) keymap_backspaces++;
        if (mods != 0) violate("Backspace sent with a modifier held");
        if (host_cursor == 0) {
            violate("Backspace past the start of the text");
            return;
        }
        memmove(&host_text[host_cursor - 1], &host_text[host_cursor], (size_t)(host_len - host_cursor) * sizeof host_text[0]);
        host_cursor--;
        host_len--;
        return;
    }
    if (kc == KC_LEFT) {
        if (host_cursor > 0) host_cursor--;
        return;
    }
    if (kc == KC_RGHT) {
        if (host_cursor < host_len) host_cursor++;
        return;
    }
    if (command) {
        return;  // a shortcut: it reaches the host, it types nothing
    }

    uint32_t ch = us_char(kc, shift);
    if (ch != 0) {
        host_insert(ch);
    }
}

// ---------------------------------------------------------------------------
// The QMK stand-ins keymap.c calls
// ---------------------------------------------------------------------------

static uint8_t real_mods;
static uint8_t weak_mods;
static uint8_t oneshot_mods;
static bool    caps_word;

uint8_t get_mods(void) { return real_mods; }
void    set_mods(uint8_t mods) { real_mods = mods; }
void    clear_mods(void) { real_mods = 0; }
uint8_t get_weak_mods(void) { return weak_mods; }
void    set_weak_mods(uint8_t mods) { weak_mods = mods; }
void    clear_weak_mods(void) { weak_mods = 0; }
uint8_t get_oneshot_mods(void) { return oneshot_mods; }
void    set_oneshot_mods(uint8_t mods) { oneshot_mods = mods; }
void    clear_oneshot_mods(void) { oneshot_mods = 0; }
void    send_keyboard_report(void) {}
bool    is_caps_word_on(void) { return caps_word; }
void    caps_word_off(void) { caps_word = false; }
void    clear_oneshot_layer_state(oneshot_fullfillment_t state) { (void)state; }

static bool is_basic(uint16_t kc) {
    return kc <= QK_BASIC_MAX;
}

static uint8_t mods5_to_8(uint8_t m) {
    return (m & 0x10) ? (uint8_t)((m & 0x0F) << 4) : (uint8_t)(m & 0x0F);
}

void tap_code16(uint16_t code) {
    uint8_t extra = 0;
    if (IS_QK_MODS(code)) {
        extra = mods5_to_8(QK_MODS_GET_MODS(code));
        code  = QK_MODS_GET_BASIC_KEYCODE(code);
    }
    host_tap((uint8_t)code, real_mods | weak_mods | oneshot_mods | extra);
}

void tap_code(uint8_t code) { tap_code16(code); }

// ---------------------------------------------------------------------------
// QMK core, as far as the keymap can tell: deliver one resolved event
// ---------------------------------------------------------------------------

static void deliver(uint16_t keycode, bool pressed, uint8_t tap_count, bool combo) {
    keyrecord_t record;
    memset(&record, 0, sizeof record);
    record.event.pressed = pressed;
    record.event.type    = combo ? COMBO_EVENT : KEY_EVENT;
    record.tap.count     = tap_count;
    record.keycode       = combo ? keycode : 0;

    if (pressed) {
        weak_mods = 0;  // action_exec() clears weak mods on every press
    }

    // The keymap may erase exactly one character, and only for an adaptive
    // press. Anything else is a deletion nobody asked for.
    keymap_backspaces = 0;
    inside_keymap     = true;
    bool handled      = !process_record_user(keycode, &record);
    inside_keymap     = false;
    if (keymap_backspaces > ((pressed && hd_is_adaptive_key(keycode)) ? 1 : 0)) {
        violate(hd_is_adaptive_key(keycode) ? "more than one Backspace for one adaptive press" : "Backspace sent on behalf of a key that is not adaptive");
    }
    if (handled) {
        return;  // which also skips process_caps_word, exactly as in QMK
    }

    uint16_t kc = keycode;
    if (IS_QK_MOD_TAP(kc)) {
        if (tap_count == 0) {
            uint8_t m = mods5_to_8(QK_MOD_TAP_GET_MODS(kc));
            real_mods = pressed ? (real_mods | m) : (real_mods & (uint8_t)~m);
            return;
        }
        kc = QK_MOD_TAP_GET_TAP_KEYCODE(kc);
    } else if (IS_QK_LAYER_TAP(kc)) {
        if (tap_count == 0) {
            return;  // a layer going on or off types nothing
        }
        kc = QK_LAYER_TAP_GET_TAP_KEYCODE(kc);
    }

    if (kc == CW_TOGG) {
        if (pressed) caps_word = !caps_word;
        return;
    }
    if (kc >= KC_LEFT_CTRL && kc <= KC_RIGHT_GUI) {
        uint8_t m = (uint8_t)MOD_BIT(kc);
        real_mods = pressed ? (real_mods | m) : (real_mods & (uint8_t)~m);
        return;
    }
    if (!pressed) {
        return;
    }

    uint8_t  extra = 0;
    uint16_t basic = kc;
    if (IS_QK_MODS(kc)) {
        extra = mods5_to_8(QK_MODS_GET_MODS(kc));
        basic = QK_MODS_GET_BASIC_KEYCODE(kc);
    } else if (!is_basic(kc)) {
        return;  // MO, OSL, TG and friends
    }

    // process_caps_word(), with the default caps_word_press_user().
    if (caps_word) {
        if ((basic >= KC_A && basic <= KC_Z) || kc == KC_MINS) {
            weak_mods |= MOD_BIT(KC_LSFT);
        } else if (!((basic >= KC_1 && basic <= KC_0) || basic == KC_BSPC || basic == KC_DEL || kc == KC_UNDS)) {
            caps_word = false;
        }
    }

    host_tap((uint8_t)basic, real_mods | weak_mods | oneshot_mods | extra);
}

// ---------------------------------------------------------------------------
// Tokens -> events
// ---------------------------------------------------------------------------

enum { ORDER_SETTLED, ORDER_ROLLED, ORDER_COUNT };
enum { SHIFT_EARLY, SHIFT_HELD, SHIFT_COUNT };

typedef struct {
    uint16_t keycode;
    uint8_t  tap_count;
    bool     combo;
    bool     active;
} held_t;

static int    order_mode;
static int    shift_mode;
static held_t pending_release;  // rolled: the previous tap, not yet released
static held_t held_shift;       // a Shift token's modifier, not yet released
static held_t held_layer;       // the layer key under a Key() from a layer

static void release(held_t *h) {
    if (h->active) {
        h->active = false;
        deliver(h->keycode, false, h->tap_count, h->combo);
    }
}

// Press now; release now (settled) or after the next press (rolled).
static void tap(uint16_t keycode, uint8_t tap_count, bool combo) {
    held_t previous = pending_release;
    pending_release = (held_t){0};

    if (order_mode == ORDER_SETTLED) {
        release(&previous);
    }
    deliver(keycode, true, tap_count, combo);
    release(&previous);

    held_t this = {keycode, tap_count, combo, true};
    if (order_mode == ORDER_SETTLED) {
        release(&this);
    } else {
        pending_release = this;
    }
}

static uint8_t tap_count_for(uint16_t keycode) {
    return (IS_QK_MOD_TAP(keycode) || IS_QK_LAYER_TAP(keycode)) ? 1 : 0;
}

static uint16_t tap_side(uint16_t keycode) {
    if (IS_QK_MOD_TAP(keycode)) return QK_MOD_TAP_GET_TAP_KEYCODE(keycode);
    if (IS_QK_LAYER_TAP(keycode)) return QK_LAYER_TAP_GET_TAP_KEYCODE(keycode);
    return keycode;
}

// What a key on `layer` types when tapped with no Shift held, as a character.
static uint32_t key_char(uint16_t keycode) {
    switch (keycode) {
        case P_DOT_SLSH:  return '.';
        case P_COMM_QUES: return ',';
        case P_QUOT_DQUO: return '\'';
    }
    uint16_t kc = tap_side(keycode);
    if (IS_QK_MODS(kc)) {
        uint8_t m = mods5_to_8(QK_MODS_GET_MODS(kc));
        if (m & ~MOD_MASK_SHIFT) return 0;
        return us_char((uint8_t)QK_MODS_GET_BASIC_KEYCODE(kc), true);
    }
    if (!is_basic(kc)) return 0;
    return us_char((uint8_t)kc, false);
}

// Find the key that types `ch`. Base first; then the layers reached by a hold.
static bool find_key(uint32_t ch, uint16_t *keycode, int *layer) {
    static const int search[] = {_BASE, _SYM, _NUM};
    for (size_t s = 0; s < ARRAY_SIZE(search); s++) {
        for (int i = 0; i < MATRIX_COLS; i++) {
            uint16_t kc = keymaps[search[s]][0][i];
            if (kc != KC_NO && kc != KC_TRNS && key_char(kc) == ch) {
                *keycode = kc;
                *layer   = search[s];
                return true;
            }
        }
    }
    return false;
}

static uint16_t layer_hold_key(int layer) {
    for (int i = 0; i < MATRIX_COLS; i++) {
        uint16_t kc = keymaps[_BASE][0][i];
        if (IS_QK_LAYER_TAP(kc) && QK_LAYER_TAP_GET_LAYER(kc) == layer) {
            return kc;
        }
    }
    return KC_NO;
}

static bool type_char(uint32_t ch) {
    uint16_t keycode;
    int      layer;
    if (!find_key(ch, &keycode, &layer)) {
        return false;
    }
    if (layer == _BASE) {
        tap(keycode, tap_count_for(keycode), false);
        return true;
    }
    // From a layer: hold its key, tap, let go. The hold is delivered the way
    // QMK delivers one -- a press record with tap.count == 0.
    release(&pending_release);
    held_layer = (held_t){layer_hold_key(layer), 0, false, true};
    deliver(held_layer.keycode, true, 0, false);
    deliver(keycode, true, 0, false);
    deliver(keycode, false, 0, false);
    release(&held_layer);
    return true;
}

static uint16_t named_key(const char *name) {
    static const struct {
        const char *name;
        uint16_t    keycode;
    } names[] = {
        {"Space", SPC_SYM}, {"Period", P_DOT_SLSH}, {"Comma", P_COMM_QUES}, {"Apostrophe", P_QUOT_DQUO}, {"Repeat", REP_NAV}, {"Magic", HD_MAGIC}, {"More", HD_MORE}, {"Arcane", HD_ARCANE}, {"CapsWord", CW_TOGG}, {"Bspc", KC_BSPC}, {"Del", KC_DEL}, {"Left", KC_LEFT}, {"Right", KC_RGHT}, {"Enter", KC_ENT}, {"Esc", KC_ESC}, {"Tab", KC_TAB},
    };
    for (size_t i = 0; i < ARRAY_SIZE(names); i++) {
        if (strcmp(name, names[i].name) == 0) return names[i].keycode;
    }
    if (strlen(name) == 1) {
        uint16_t keycode;
        int      layer;
        char     c = name[0];
        if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
        if (find_key((uint32_t)c, &keycode, &layer) && layer == _BASE) return keycode;
    }
    return KC_NO;
}

static bool is_adaptive(const char *token) {
    return strcmp(token, "Magic") == 0 || strcmp(token, "More") == 0 || strcmp(token, "Arcane") == 0;
}

// The home-row key that gives a modifier, avoiding the key being typed.
static uint16_t modifier_key(const char *mod, uint16_t avoid) {
    if (strcmp(mod, "Shift") == 0) return avoid == HRM_A ? HRM_T : HRM_A;
    if (strcmp(mod, "Ctrl") == 0) return avoid == HRM_I ? HRM_C : HRM_I;
    if (strcmp(mod, "Alt") == 0) return avoid == HRM_H ? HRM_S : HRM_H;
    if (strcmp(mod, "Gui") == 0) return avoid == HRM_E ? HRM_N : HRM_E;
    return KC_NO;
}

// "T+K": the chord whose two keys these are, in either order.
static bool chord(const char *a, const char *b, uint16_t *result) {
    uint16_t ka = named_key(a), kb = named_key(b);
    if (ka == KC_NO || kb == KC_NO) return false;
    for (size_t i = 0; i < ARRAY_SIZE(key_combos); i++) {
        const uint16_t *k = key_combos[i].keys;
        if (k[2] == COMBO_END && ((k[0] == ka && k[1] == kb) || (k[0] == kb && k[1] == ka))) {
            *result = key_combos[i].keycode;
            return true;
        }
    }
    return false;
}

static bool run_token(const char *token) {
    // A held Shift stays down only across the adaptive presses that follow.
    if (!is_adaptive(token)) {
        release(&held_shift);
    }

    char buf[64];
    snprintf(buf, sizeof buf, "%s", token);

    if (strncmp(buf, "Hold(", 5) == 0 && buf[strlen(buf) - 1] == ')') {
        buf[strlen(buf) - 1] = '\0';
        const char *what     = buf + 5;
        uint16_t    keycode  = modifier_key(what, KC_NO);
        if (keycode == KC_NO) {
            if (strcmp(what, "NAV") == 0) keycode = REP_NAV;
            if (strcmp(what, "SYM") == 0) keycode = SPC_SYM;
            if (strcmp(what, "NUM") == 0) keycode = R_NUM;
        }
        if (keycode == KC_NO) return false;
        release(&pending_release);
        deliver(keycode, true, 0, false);
        deliver(keycode, false, 0, false);
        return true;
    }

    if (strncmp(buf, "Key(", 4) == 0 && buf[strlen(buf) - 1] == ')' && strlen(buf) == 6) {
        return type_char((uint32_t)(unsigned char)buf[4]);
    }

    char *plus = strchr(buf, '+');
    if (plus != NULL) {
        *plus            = '\0';
        const char *head = buf;
        const char *rest = plus + 1;

        if (modifier_key(head, KC_NO) != KC_NO) {
            // Modifier + key, or Shift + chord.
            uint16_t    keycode = KC_NO;
            bool        combo   = false;
            const char *plus2   = strchr(rest, '+');
            if (plus2 != NULL) {
                char a[32];
                snprintf(a, sizeof a, "%.*s", (int)(plus2 - rest), rest);
                if (!chord(a, plus2 + 1, &keycode)) return false;
                combo = true;
            } else {
                keycode = named_key(rest);
                if (keycode == KC_NO) return false;
            }
            release(&pending_release);
            held_t mod = {modifier_key(head, keycode), 0, false, true};
            deliver(mod.keycode, true, 0, false);
            tap(keycode, combo ? 0 : tap_count_for(keycode), combo);
            if (strcmp(head, "Shift") == 0 && shift_mode == SHIFT_HELD) {
                held_shift = mod;
            } else {
                release(&mod);
            }
            return true;
        }

        uint16_t result;
        if (!chord(head, rest, &result)) return false;
        tap(result, 0, true);
        return true;
    }

    uint16_t keycode = named_key(buf);
    if (keycode != KC_NO) {
        tap(keycode, tap_count_for(keycode), false);
        return true;
    }
    if (strlen(buf) == 1) {
        return type_char((uint32_t)(unsigned char)buf[0]);  // q and z live on _SYM
    }
    return false;
}

// ---------------------------------------------------------------------------
// Running a case
// ---------------------------------------------------------------------------

static void reset(void) {
    host_len = host_cursor = 0;
    compose_state          = 0;
    violation[0]           = '\0';
    real_mods = weak_mods = oneshot_mods = 0;
    caps_word                            = false;
    pending_release = held_shift = held_layer = (held_t){0};

    // keymap.c's own state
    hd_ctx_clear();
    hd_accent_base        = KC_NO;
    hd_accent_step        = 0;
    hd_accent_upper       = false;
    hd_repeat_last        = KC_NO;
    hd_repeat_mods        = 0;
    hd_repeat_seq         = NULL;
    hd_repeat_seq_shifted = false;
}

static void utf8(char *out, size_t size) {
    size_t n = 0;
    for (int i = 0; i < host_len && n + 5 < size; i++) {
        uint32_t cp = host_text[i];
        if (cp < 0x80) {
            out[n++] = (char)cp;
        } else if (cp < 0x800) {
            out[n++] = (char)(0xC0 | (cp >> 6));
            out[n++] = (char)(0x80 | (cp & 0x3F));
        } else {
            out[n++] = (char)(0xE0 | (cp >> 12));
            out[n++] = (char)(0x80 | ((cp >> 6) & 0x3F));
            out[n++] = (char)(0x80 | (cp & 0x3F));
        }
    }
    out[n] = '\0';
}

// Returns false if a token could not be understood.
static bool run_case(const char *input, char *out, size_t size, bool trace) {
    char line[2048];
    snprintf(line, sizeof line, "%s", input);
    reset();

    for (char *token = strtok(line, " "); token != NULL; token = strtok(NULL, " ")) {
        if (!run_token(token)) {
            snprintf(out, size, "?? unknown token '%s'", token);
            return false;
        }
        if (trace) {
            utf8(out, size);
            printf("  %-12s %s\n", token, out);
        }
    }
    release(&pending_release);
    release(&held_shift);

    if (compose_state != 0) violate("Compose sequence left unfinished");
    // Caps Word's own weak Shift legitimately outlives the last letter: QMK
    // only clears weak mods on the next press.
    if (real_mods != 0 || oneshot_mods != 0 || (!caps_word && weak_mods != 0)) violate("a modifier is still held at the end");

    utf8(out, size);
    return true;
}

// The briefs write a typed space as U+2420 so it stays visible in a table.
static void unvisible_spaces(char *s) {
    char *w = s;
    for (char *r = s; *r != '\0';) {
        if ((unsigned char)r[0] == 0xE2 && (unsigned char)r[1] == 0x90 && (unsigned char)r[2] == 0xA0) {
            *w++ = ' ';
            r += 3;
        } else {
            *w++ = *r++;
        }
    }
    *w = '\0';
}

// A correction: a row of the review material whose expectation was wrong.
// The case files keep what the material says; this is the old-to-new record.
typedef struct {
    char *file;
    char *input;
    char *old;
    char *corrected;
    char *source;
    bool  used;
} correction_t;

static correction_t corrections[64];
static int          correction_count;

static char *field(char **cursor) {
    char *start = *cursor;
    if (start == NULL) return NULL;
    char *tab = strchr(start, '\t');
    if (tab != NULL) {
        *tab    = '\0';
        *cursor = tab + 1;
    } else {
        *cursor = NULL;
    }
    return start;
}

static void load_corrections(const char *path) {
    FILE *f = fopen(path, "r");
    if (f == NULL) {
        perror(path);
        exit(2);
    }
    char line[2048];
    while (fgets(line, sizeof line, f) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0' || line[0] == '#') continue;
        char *cursor = line;
        char *file = field(&cursor), *input = field(&cursor), *old = field(&cursor), *corrected = field(&cursor), *source = field(&cursor);
        if (source == NULL || correction_count >= (int)ARRAY_SIZE(corrections)) {
            fprintf(stderr, "%s: a correction needs five fields: %s\n", path, line);
            exit(2);
        }
        correction_t *c = &corrections[correction_count++];
        c->file         = strdup(file);
        c->input        = strdup(input);
        c->old          = strdup(old);
        c->corrected    = strdup(corrected);
        c->source       = strdup(source);
        unvisible_spaces(c->old);
        unvisible_spaces(c->corrected);
    }
    fclose(f);
}

int main(int argc, char **argv) {
    static const char *order_names[] = {"settled", "rolled"};
    static const char *shift_names[] = {"shift released early", "shift held through"};
    char               got[4096];

    if (argc == 3 && strcmp(argv[1], "--trace") == 0) {
        order_mode = ORDER_SETTLED;
        shift_mode = SHIFT_EARLY;
        bool ok    = run_case(argv[2], got, sizeof got, true);
        if (!ok) printf("%s\n", got);
        if (violation[0] != '\0') printf("  VIOLATION: %s\n", violation);
        return ok && violation[0] == '\0' ? 0 : 1;
    }

    int  unchanged = 0, corrected = 0, additional = 0, runs = 0, failures = 0;
    bool own = false;

    for (int a = 1; a < argc; a++) {
        if (strcmp(argv[a], "--corrections") == 0 && a + 1 < argc) {
            load_corrections(argv[++a]);
            continue;
        }
        if (strcmp(argv[a], "--additional") == 0) {
            own = true;
            continue;
        }
        FILE *f = fopen(argv[a], "r");
        if (f == NULL) {
            perror(argv[a]);
            return 2;
        }
        const char *name = strrchr(argv[a], '/');
        name             = name != NULL ? name + 1 : argv[a];
        int  file_cases = 0, file_corrected = 0, file_failures = 0;
        char line[2048];
        while (fgets(line, sizeof line, f) != NULL) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] == '\0' || line[0] == '#') continue;
            char *cursor = line;
            char *input = field(&cursor), *expected = field(&cursor);
            if (expected == NULL) {
                fprintf(stderr, "%s: line without a tab: %s\n", name, line);
                return 2;
            }
            unvisible_spaces(expected);

            bool failed = false, was_corrected = false;
            for (int c = 0; c < correction_count; c++) {
                correction_t *fix = &corrections[c];
                if (strcmp(fix->file, name) != 0 || strcmp(fix->input, input) != 0) continue;
                if (strcmp(fix->old, expected) != 0) {
                    // The material has moved on. Do not paper over it.
                    printf("STALE correction for %s: %s\n     the material now expects \"%s\", the correction was written against \"%s\"\n", name, input, expected, fix->old);
                    failed = true;
                }
                fix->used     = true;
                expected      = fix->corrected;
                was_corrected = true;
            }

            file_cases++;
            if (own) {
                additional++;
            } else if (was_corrected) {
                corrected++;
                file_corrected++;
            } else {
                unchanged++;
            }

            bool has_shift = strstr(input, "Shift+") != NULL;
            for (order_mode = 0; order_mode < ORDER_COUNT && !failed; order_mode++) {
                for (shift_mode = 0; shift_mode < (has_shift ? SHIFT_COUNT : 1) && !failed; shift_mode++) {
                    runs++;
                    bool ok = run_case(input, got, sizeof got, false);
                    if (!ok || violation[0] != '\0' || strcmp(got, expected) != 0) {
                        failed = true;
                        printf("FAIL %s [%s%s%s]\n     %s\n     got      \"%s\"\n     expected \"%s\"\n", name, order_names[order_mode], has_shift ? ", " : "", has_shift ? shift_names[shift_mode] : "", input, got, expected);
                        if (violation[0] != '\0') printf("     violation: %s\n", violation);
                    }
                }
            }
            if (failed) {
                failures++;
                file_failures++;
            }
        }
        fclose(f);
        printf("%-24s %4d cases", name, file_cases);
        if (file_corrected > 0) printf("  %d corrected", file_corrected);
        printf("  %d failed\n", file_failures);
    }

    if (correction_count > 0) printf("\n");
    for (int c = 0; c < correction_count; c++) {
        correction_t *fix = &corrections[c];
        if (!fix->used) {
            printf("UNUSED correction (no such case in %s): %s\n", fix->file, fix->input);
            failures++;
        } else {
            printf("corrected  %-22s \"%s\" -> \"%s\"   (%s)\n", fix->input, fix->old, fix->corrected, fix->source);
        }
    }

    printf("\nreview material  %4d cases: %d unchanged, %d corrected, 0 skipped\n", unchanged + corrected, unchanged, corrected);
    printf("additional       %4d cases\n", additional);
    printf("total            %4d cases, %d runs, %d failed\n", unchanged + corrected + additional, runs, failures);
    return failures == 0 ? 0 : 1;
}
