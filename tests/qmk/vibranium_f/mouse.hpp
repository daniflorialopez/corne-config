// What the Mouse-layer tests share: where things are on the layer, and a
// fixture that gets into it and out again.
//
// The layout is written down ONCE, here. Every test presses a position by
// what it does (kRight, kClick), so a change of layout is a change to this
// file and to nothing else.
#pragma once

#include "events.hpp"

#include <string>
#include <vector>

extern "C" {
uint8_t vib_keys_on(const char *layer);
}

namespace {

// ---- Where things are -------------------------------------------------------

struct Place {
    const char *name;  // base-layer name of the physical key
    const char *does;  // what the pointer is asked to do; "" passes through
};

inline void PrintTo(const Place &place, std::ostream *os) {
    *os << place.name;
}

// The right hand with Mouse on, inner column to pinky: the table of the MOUSE
// design v1.1. The pointer is where Nav has its arrows, the wheel where Nav
// has Page Up, Page Down, Home and End.
const Place places[] = {
    {"Enter", "WheelUp"},   {"Esc", "WheelLeft"}, {"Period", "Up"},   {"Comma", "WheelRight"}, {"Apostrophe", ""},
    {"Magic", "WheelDown"}, {"a", "Left"},        {"e", "Down"},      {"i", "Right"},          {"h", "Button1"},
    {"More", ""},           {"u", "Button1"},     {"o", "Button2"},   {"y", "Button3"},        {"b", ""},
};

const char *const kLeft       = "a";
const char *const kDown       = "e";
const char *const kUp         = "Period";
const char *const kRight      = "i";
const char *const kWheelUp    = "Enter";
const char *const kWheelDown  = "Magic";
const char *const kWheelLeft  = "Esc";
const char *const kWheelRight = "Comma";
const char *const kClick      = "u";  // the left button, for clicks
const char *const kDrag       = "h";  // the left button again, to hold
const char *const kRightClick = "o";
const char *const kMiddle     = "y";

// The precision thumb: the right inner one, Repeat/Nav on the base layer.
const char *const kPrecise = "Repeat";

// Everything else passes through to the layer beneath. J is the way out and
// is in neither list.
const char *const open_elsewhere[] = {
    // the left hand
    "x", "w", "m", "g",
    "s", "c", "n", "t", "k",
    "f", "p", "l", "d", "v",
    // the extra columns
    "Lang", "Tab", "Sys", "SysRight",
    // the thumbs, but for the right inner one: kPrecise
    "CapsWord", "Arcane", "r", "Space", "Bspc",
};

// How many of the forty positions the layer assigns: the ones above that do
// something, J, and the precision thumb.
const int kAssigned = 14;

inline std::vector<Place> assigned_places() {
    std::vector<Place> out;
    for (const Place &place : places) {
        if (place.does[0] != '\0') out.push_back(place);
    }
    return out;
}

inline std::vector<const char *> open_positions() {
    std::vector<const char *> out(std::begin(open_elsewhere), std::end(open_elsewhere));
    for (const Place &place : places) {
        if (place.does[0] == '\0') out.push_back(place.name);
    }
    return out;
}

const char *const defaults[] = {"BASE", "QWERTY"};

// ---- The ordinary speed -----------------------------------------------------

// QMK's accelerated ramp, from the settings the build was made with: the size
// of step number n of a direction held from a standstill, 0 being the step of
// the press itself. test_mouse_speed.cpp has the same ramp as plain numbers.
// The other tests only need to say "the ordinary speed" and say it through
// here, so that a change of top speed is no change to them.
inline int ordinary_step(int n) {
    if (n == 0) return MOUSEKEY_MOVE_DELTA;
    const int top  = MOUSEKEY_MOVE_DELTA * MOUSEKEY_MAX_SPEED;
    const int unit = n >= MOUSEKEY_TIME_TO_MAX ? top : top * n / MOUSEKEY_TIME_TO_MAX;
    return unit > MOUSEKEY_MOVE_MAX ? MOUSEKEY_MOVE_MAX : unit == 0 ? 1 : unit;
}

// Steps first to first + count - 1 of that ramp, the way steps() prints them.
inline std::string ordinary_steps(int first, int count) {
    std::string out;
    for (int n = first; n < first + count; n++) {
        if (!out.empty()) out += " ";
        out += std::to_string(ordinary_step(n));
    }
    return out;
}

// ---- The fixture ------------------------------------------------------------

class Mouse : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    // One key with another held: a Sys key, or a thumb.
    void under(const std::string &hold, const std::string &name) {
        down(hold, 300);
        settled(name);
        up(hold, 300);
    }

    void repeat() { settled("Repeat"); }

    // In by Sys + J, which is the way in from both default layers.
    void mouse_on() {
        under("Sys", "j");
        ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
        forget();
    }

    void mouse_off() {
        settled("j");
        EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
    }

    // Everything that reached the host, as one string.
    std::string sent() const {
        return "keys[" + reports() + "] consumer[" + extras() + "] mouse[" + mouse() + "]";
    }

    // Nothing held at the host and no layer on.
    void expect_at_rest() {
        EXPECT_EQ(last_report(), "-") << trace();
        EXPECT_EQ(last_extra(), "-") << trace();
        EXPECT_EQ(last_mouse(), "-") << trace();
        for (const char *layer : {"NAV", "SYM", "NUM", "LANG", "SYS", "MOUSE"}) {
            EXPECT_FALSE(vib_layer_on(layer)) << layer << "\n" << trace();
        }
    }

    // No report for this long: nothing is still moving the pointer or the
    // wheel.
    void expect_still(unsigned ms = 500) {
        const size_t before = mouse_log.size();
        idle_for(ms);
        EXPECT_EQ(mouse_log.size(), before) << "the pointer or the wheel is still going\n" << trace();
    }
};

}  // namespace
