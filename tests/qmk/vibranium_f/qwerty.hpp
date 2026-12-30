// QWERTY v2 of 30 December 2026: what the two QWERTY test files share.
//
// The fixture's own names for the forty positions are Vibranium's ("x" is the
// top left key). The tests here are about QWERTY, so they name a position by
// what QWERTY has on it, and at() translates.

#pragma once

#include "mouse.hpp"

extern "C" {
int8_t   vib_layer_number(const char *name);
uint16_t vib_keycode_at(const char *layer, const char *name);
void     vib_power_cycle(void);
bool     vib_oneshot_layer_armed(void);
}

namespace {

struct QKey {
    const char *q;         // the key as QWERTY has it
    const char *position;  // the fixture's name for the position
};

// Row by row, each half from left to right as the typist sees it.
const QKey qletters[] = {
    {"q", "x"}, {"w", "w"}, {"e", "m"}, {"r", "g"}, {"t", "j"},      {"y", "Enter"}, {"u", "Esc"}, {"i", "Period"}, {"o", "Comma"}, {"p", "Apostrophe"},
    {"a", "s"}, {"s", "c"}, {"d", "n"}, {"f", "t"}, {"g", "k"},      {"h", "Magic"}, {"j", "a"},   {"k", "e"},      {"l", "i"},     {";", "h"},
    {"z", "f"}, {"x", "p"}, {"c", "l"}, {"v", "d"}, {"b", "v"},      {"n", "More"},  {"m", "u"},   {",", "o"},      {".", "y"},     {"/", "b"},
};

// The other ten: the four keys of the extra columns and the six thumbs.
const QKey qothers[] = {
    {"LangTop", "Lang"}, {"NavTop", "Tab"}, {"Sys", "Sys"}, {"SysRight", "SysRight"},
    {"CapsWord", "CapsWord"}, {"Lang", "Arcane"}, {"Nav", "r"}, {"Fn", "Repeat"}, {"Space", "Space"}, {"Bspc", "Bspc"},
};

inline std::string at(const std::string &q) {
    for (const QKey &k : qletters) {
        if (q == k.q) return k.position;
    }
    for (const QKey &k : qothers) {
        if (q == k.q) return k.position;
    }
    ADD_FAILURE() << "no QWERTY key called " << q;
    return "x";
}

const char *const lang_keys[] = {"LangTop", "Lang"};
const char *const nav_keys[]  = {"NavTop", "Nav"};
const char *const sys_keys[]  = {"Sys", "SysRight"};

class Qwerty : public Mouse {
   public:
    Qwerty() { vib_default_layer("QWERTY"); }

    void qdown(const std::string &q, unsigned then_ms) { down(at(q), then_ms); }
    void qup(const std::string &q, unsigned then_ms) { up(at(q), then_ms); }

    // One unhurried keystroke, and time for everything to settle after it.
    void hit(const std::string &q) { settled(at(q)); }

    // One key with another held.
    void with(const std::string &hold, const std::string &q) { under(at(hold), at(q)); }

    // Keys one after the other at an ordinary typing pace: 40 ms down, 50 ms
    // to the next, no two down at once. Each character is a key; a blank is
    // the Space thumb.
    void write(const std::string &keys) {
        for (char c : keys) {
            tap(c == ' ' ? std::string("Space") : at(std::string(1, c)));
        }
        idle_for(300);
    }

    // What the host has been sent as text since the last call.
    std::string typed() {
        const std::string out = text();
        host_reset();
        return out;
    }

    // Nothing held at the host, no layer on, no Lang waiting, speeds ordinary.
    void expect_clean() {
        expect_at_rest();
        EXPECT_FALSE(vib_layer_on("QFN")) << trace();
        EXPECT_FALSE(vib_oneshot_layer_armed()) << trace();
        EXPECT_EQ(mk_max_speed, MOUSEKEY_MAX_SPEED) << trace();
        EXPECT_EQ(mk_wheel_max_speed, MOUSEKEY_WHEEL_MAX_SPEED) << trace();
    }
};

}  // namespace
