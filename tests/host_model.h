// The host, as both test harnesses see it: a line of text, a cursor, and xkb's
// Compose with compose:menu on a US layout.
//
// Fed one key-down at a time with the modifiers that were down with it. It is
// shared by tests/sim (resolved events into keymap.c) and tests/qmk (raw timed
// presses through QMK's own tap-hold and combo code), so the two agree on what
// a sequence of HID events displays. Plain C that also compiles as C++.
//
// A "violation" is something the text alone would not show: a Backspace or a
// Compose key sent with a modifier held, a Backspace past the start of the
// text, a Compose sequence that matches nothing.
#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>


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

static void host_reset(void) {
    host_len = host_cursor = 0;
    compose_state          = 0;
    violation[0]           = '\0';
    inside_keymap          = false;
    keymap_backspaces      = 0;
}

static void host_utf8(char *out, size_t size) {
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
