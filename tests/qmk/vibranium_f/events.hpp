// The fixture of the event-level tests, shared by test_events.cpp (the base
// layer and the adaptive keys) and test_nav.cpp (the Nav layer).
//
// It maps every layer of the real keymap onto QMK's test matrix, presses and
// releases matrix positions at given milliseconds, and records what QMK sends
// to the host: every HID keyboard report, in order. Three views of that:
//
//   text()     what a US-layout host with compose:menu would display
//   chords()   every key press with the modifiers down at that moment:
//              "Ctrl+Left Ctrl+Left Ctrl+Right"
//   reports()  every report, so that press and release ORDER can be checked:
//              "Alt | Alt+Tab | Alt | -"       ("-" is the empty report)
//
// and last_report(), what the host holds at this moment.
//
// Two more streams, for the Sys and Mouse layers, which the three views above
// leave out:
//
//   extras()   the consumer reports -- media keys, volume, brightness -- in
//              order: "Vol+ | -"                ("-" is the release)
//   mouse()    what the pointer was asked to do, each thing once, in the
//              order it first happened: "Left Button2"
//
// with last_extra() and last_mouse() for what is held now, and boots(), how
// often the jump to the bootloader was asked for.
//
// The mouse reports are also kept as numbers, each with the millisecond it
// was sent at, for how FAR and how FAST the pointer goes and for the order of
// button presses and releases:
//
//   buttons()   the buttons every time they change: "Button1 | -"
//   steps('x')  the steps along one axis, x y v or h, in order: "8 2 5 8"
//   gaps('x')   the milliseconds between those steps: "11 21 21"
//
// and mouse_log itself, every report.
//
// Keys are named after what they are on the base layer, whatever layer is
// active: "u" is the physical U key, which is word-left while Nav is held.
#pragma once

#include "keyboard_report_util.hpp"
#include "keycode.h"
#include "test_common.hpp"
#include "action_tapping.h"
#include "test_fixture.hpp"
#include "test_keymap_key.hpp"

#include <cstdio>
#include <map>
#include <memory>
#include <string>
#include <vector>

extern "C" {
#include "../../host_model.h"

extern const uint16_t keymaps[][MATRIX_ROWS][MATRIX_COLS];
uint8_t               keymap_layer_count(void);
uint16_t              vib_keycode(const char *name);
void                  vib_reset(void);
void                  vib_default_layer(const char *name);
bool                  vib_layer_on(const char *name);
bool                  vib_default_layer_is(const char *name);
bool                  vib_combos_on(void);
bool                  vib_hands_swapped(void);
void                  vib_swap_hands(bool on);
uint8_t               vib_boots(void);
uint16_t              vib_repeat_key(void);
uint8_t               vib_repeat_mods(void);
bool                  vib_repeat_compose(void);
bool                  vib_reverse_open(void);
uint16_t              vib_qmk_last_key(void);
}

using testing::_;
using testing::AnyNumber;
using testing::Invoke;

namespace {

struct KeyDown {
    uint8_t key;
    uint8_t mods;
};

// One mouse report: when it was sent, how far it moves the pointer (x, y) and
// the wheel (v, h), and the buttons it holds.
struct MouseStep {
    uint32_t at;
    int      x, y, v, h;
    unsigned buttons;
};

class Events : public TestFixture {
   public:
    Events() {
        for (uint8_t layer = 0; layer < keymap_layer_count(); layer++) {
            for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
                for (uint8_t col = 0; col < MATRIX_COLS; col++) {
                    add_key(KeymapKey(layer, col, row, keymaps[layer][row][col]));
                }
            }
        }
        vib_reset();
        host_reset();
        EXPECT_CALL(driver, send_keyboard_mock(_)).Times(AnyNumber()).WillRepeatedly(Invoke([this](report_keyboard_t &report) { on_report(report); }));
        // The media keys of the Sys layer go out as consumer reports and the
        // Mouse layer as mouse reports. Both are recorded apart: the three
        // views are of the keyboard reports only.
        EXPECT_CALL(driver, send_extra_mock(_)).Times(AnyNumber()).WillRepeatedly(Invoke([this](report_extra_t &report) { on_extra(report); }));
        EXPECT_CALL(driver, send_mouse_mock(_)).Times(AnyNumber()).WillRepeatedly(Invoke([this](report_mouse_t &report) { on_mouse(report); }));

        // QMK's fixture starts every test at timer 0, and its chord code reads
        // a timer of 0 as "no chord pending". A chord key that is the very
        // first press of a test (O, E, A, T ...) then waits in the chord
        // buffer until the next key event instead of for its 45 ms: O held
        // for 300 ms and then E came out as the E+O chord, v, not as the 5 of
        // the Num layer. One idle millisecond puts every test on the path a
        // keyboard takes.
        idle_for(1);
    }

    ~Events() {
        // Every test must end with nothing held and no half-typed Compose.
        EXPECT_EQ(last_mods, 0) << "a modifier is still down\n" << trace();
        EXPECT_EQ(std::string(violation), allowed_violation) << trace();
        EXPECT_EQ(compose_state, 0) << "a Compose sequence was left unfinished\n" << trace();
        testing::Mock::VerifyAndClearExpectations(&driver);
    }

    // ---- driving the matrix --------------------------------------------------

    void down(const std::string &name, unsigned then_ms) {
        key(name).press();
        idle_for(then_ms);
    }

    void up(const std::string &name, unsigned then_ms) {
        key(name).release();
        idle_for(then_ms);
    }

    // One unhurried keystroke of fast typing: 40 ms down, 50 ms to the next.
    void tap(const std::string &name) {
        down(name, 40);
        up(name, 50);
    }

    void type(std::initializer_list<const char *> names) {
        for (const char *name : names) {
            tap(name);
        }
    }

    // Two keys of a chord, pressed 10 ms apart and both released before
    // anything else happens.
    void chord(const std::string &first, const std::string &second) {
        down(first, 10);
        down(second, 30);
        up(first, 5);
        up(second, 60);
    }

    // Longer than FLOW_TAP_TERM, so the next key is not "in the flow".
    void pause() {
        idle_for(400);
    }

    // ---- reading the host ----------------------------------------------------

    std::string text() {
        char buffer[4096];
        host_utf8(buffer, sizeof buffer);
        return buffer;
    }

    int count(uint8_t keycode) const {
        int n = 0;
        for (const KeyDown &d : downs) {
            n += d.key == keycode;
        }
        return n;
    }

    // Key presses that reached the host with Ctrl, Alt or Gui down.
    int commands() const {
        int n = 0;
        for (const KeyDown &d : downs) {
            n += (d.mods & MOD_MASK_CAG) != 0;
        }
        return n;
    }

    bool saw(uint8_t mod_mask) const {
        return (mods_seen & mod_mask) != 0;
    }

    // Every key press, with the modifiers that were down with it.
    std::string chords() const {
        std::string out;
        for (const KeyDown &d : downs) {
            if (!out.empty()) out += " ";
            out += mod_names(d.mods, true) + key_name(d.key);
        }
        return out;
    }

    // Every report QMK sent, in order.
    std::string reports() const {
        std::string out;
        for (const std::string &r : stream) {
            if (!out.empty()) out += " | ";
            out += r;
        }
        return out;
    }

    // Forget what has been sent so far, to look only at what follows.
    void forget() {
        downs.clear();
        stream.clear();
        extra_stream.clear();
        mouse_seen.clear();
        mouse_log.clear();
    }

    // Every consumer report, in order: "Vol+ | -".
    std::string extras() const {
        std::string out;
        for (const std::string &r : extra_stream) {
            if (!out.empty()) out += " | ";
            out += r;
        }
        return out;
    }

    // The consumer key the host holds right now, forget() or not.
    std::string last_extra() const {
        return current_extra;
    }

    // What the pointer was asked to do, each thing once: "Left Button2".
    std::string mouse() const {
        std::string out;
        for (const std::string &r : mouse_seen) {
            if (!out.empty()) out += " ";
            out += r;
        }
        return out;
    }

    // What the newest mouse report asks for, forget() or not; "-" for nothing.
    std::string last_mouse() const {
        return current_mouse;
    }

    // The buttons every time they change: "Button1 | -". A report that only
    // moves the pointer adds nothing here.
    std::string buttons() const {
        std::string out;
        unsigned    held = 0;
        for (const MouseStep &m : mouse_log) {
            if (m.buttons == held) continue;
            held = m.buttons;
            if (!out.empty()) out += " | ";
            out += button_names(held);
        }
        return out;
    }

    // The steps along one axis in order, the reports that do not move along
    // it left out: 'x' and 'y' for the pointer, 'v' and 'h' for the wheel.
    std::string steps(char axis) const {
        std::string out;
        for (const MouseStep &m : mouse_log) {
            const int step = along(m, axis);
            if (step == 0) continue;
            if (!out.empty()) out += " ";
            out += std::to_string(step);
        }
        return out;
    }

    // The milliseconds between one step along an axis and the next.
    std::string gaps(char axis) const {
        std::string out;
        bool        first = true;
        uint32_t    last  = 0;
        for (const MouseStep &m : mouse_log) {
            if (along(m, axis) == 0) continue;
            if (!first) {
                if (!out.empty()) out += " ";
                out += std::to_string(m.at - last);
            }
            first = false;
            last  = m.at;
        }
        return out;
    }

    // How far the reports have moved along an axis, all told.
    int travelled(char axis) const {
        int sum = 0;
        for (const MouseStep &m : mouse_log) {
            sum += along(m, axis);
        }
        return sum;
    }

    // How often the jump to the bootloader was asked for.
    int boots() const {
        return vib_boots();
    }

    // What the host holds right now: the newest report, forget() or not.
    std::string last_report() const {
        return current;
    }

    // A test that sends a Backspace as a COMMAND -- with Ctrl held, or into an
    // empty line -- trips the host model's guard against the adaptive keys
    // doing that by accident. Such a test says so, and must then trip exactly
    // that guard.
    void expect_violation(const std::string &what) {
        allowed_violation = what;
    }

    std::string trace() const {
        return "host saw: " + chords() + "\nreports:  " + reports() + "\nconsumer: " + extras() + "\nmouse:    " + mouse() + "\n";
    }

    std::vector<KeyDown>     downs;
    std::vector<std::string> stream;
    std::vector<MouseStep>   mouse_log;

   private:
    // Left-hand modifiers by name; a right-hand one, which this keymap never
    // sends, would show up as "RCtrl" and fail whatever was expected.
    static std::string mod_names(uint8_t mods, bool trailing_plus) {
        static const char *const names[8] = {"Ctrl", "Shift", "Alt", "Gui", "RCtrl", "RShift", "RAlt", "RGui"};
        std::string              out;
        for (int bit = 0; bit < 8; bit++) {
            if (mods & (1 << bit)) {
                if (!out.empty()) out += "+";
                out += names[bit];
            }
        }
        if (trailing_plus && !out.empty()) out += "+";
        return out;
    }

    static std::string key_name(uint8_t key) {
        if (key >= KC_A && key <= KC_Z) return std::string(1, static_cast<char>('A' + (key - KC_A)));
        if (key >= KC_1 && key <= KC_9) return std::string(1, static_cast<char>('1' + (key - KC_1)));
        if (key >= KC_F1 && key <= KC_F12) return "F" + std::to_string(key - KC_F1 + 1);
        switch (key) {
            case KC_0:    return "0";
            case KC_LEFT: return "Left";
            case KC_RGHT: return "Right";
            case KC_UP:   return "Up";
            case KC_DOWN: return "Down";
            case KC_HOME: return "Home";
            case KC_END:  return "End";
            case KC_PGUP: return "PgUp";
            case KC_PGDN: return "PgDn";
            case KC_TAB:  return "Tab";
            case KC_INS:  return "Ins";
            case KC_DEL:  return "Del";
            case KC_BSPC: return "Bspc";
            case KC_ENT:  return "Enter";
            case KC_ESC:  return "Esc";
            case KC_SPC:  return "Space";
            case KC_APP:  return "Compose";
            case KC_PSCR: return "PrtSc";
            case KC_SCRL: return "ScrLk";
            case KC_PAUS: return "Pause";
            case KC_NUM:  return "NumLk";
            case KC_DOT:  return ".";
            case KC_COMM: return ",";
            case KC_SLSH: return "/";
            case KC_QUOT: return "'";
            case KC_MINS: return "Minus";  // "-" is the empty report
        }
        return get_keycode_string(key);
    }

    KeymapKey &key(const std::string &name) {
        auto found = keys.find(name);
        if (found != keys.end()) {
            return *found->second;
        }
        const uint16_t keycode = vib_keycode(name.c_str());
        // Sys is on the board twice; "SysRight" is the second of the two.
        int skip = name == "SysRight" ? 1 : 0;
        for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
            for (uint8_t col = 0; col < MATRIX_COLS; col++) {
                if (keycode != KC_NO && keymaps[0][row][col] == keycode && skip-- == 0) {
                    keys[name] = std::unique_ptr<KeymapKey>(new KeymapKey(0, col, row, keycode));
                    return *keys[name];
                }
            }
        }
        ADD_FAILURE() << "no base-layer key called " << name;
        keys[name] = std::unique_ptr<KeymapKey>(new KeymapKey(0, 0, 0, KC_NO));
        return *keys[name];
    }

    // A key is "pressed" for the host when it appears in a report it was not
    // in before. QMK re-presses a key that is already down by sending one
    // report without it first, so that case is caught as well.
    void on_report(const report_keyboard_t &report) {
        mods_seen |= report.mods;
        last_mods = report.mods;

        std::string shown = mod_names(report.mods, false);
        for (uint8_t k : report.keys) {
            if (k != 0) {
                if (!shown.empty()) shown += "+";
                shown += key_name(k);
            }
        }
        current = shown.empty() ? "-" : shown;
        stream.push_back(current);

        for (uint8_t k : report.keys) {
            bool was_down = false;
            for (uint8_t p : previous) {
                was_down |= p == k;
            }
            if (k != 0 && !was_down) {
                downs.push_back({k, report.mods});
                host_tap(k, report.mods);
            }
        }
        memcpy(previous, report.keys, sizeof previous);
    }

    static std::string consumer_name(uint16_t usage) {
        switch (usage) {
            case 0:                    return "-";
            case AUDIO_MUTE:           return "Mute";
            case AUDIO_VOL_DOWN:       return "Vol-";
            case AUDIO_VOL_UP:         return "Vol+";
            case BRIGHTNESS_DOWN:      return "Bri-";
            case BRIGHTNESS_UP:        return "Bri+";
            case TRANSPORT_PREV_TRACK: return "Prev";
            case TRANSPORT_PLAY_PAUSE: return "Play";
            case TRANSPORT_NEXT_TRACK: return "Next";
            case TRANSPORT_STOP:       return "Stop";
        }
        char buffer[16];
        snprintf(buffer, sizeof buffer, "0x%03X", usage);
        return buffer;
    }

    // QMK sends a release for the system page as well, at every layer change;
    // nothing on this keymap ever presses a system key, so only a press there
    // would be news.
    void on_extra(const report_extra_t &report) {
        if (report.report_id != REPORT_ID_CONSUMER) {
            if (report.usage != 0) extra_stream.push_back("System " + consumer_name(report.usage));
            return;
        }
        current_extra = consumer_name(report.usage);
        extra_stream.push_back(current_extra);
    }

    static int along(const MouseStep &m, char axis) {
        switch (axis) {
            case 'x': return m.x;
            case 'y': return m.y;
            case 'v': return m.v;
            case 'h': return m.h;
        }
        ADD_FAILURE() << "no axis called " << axis;
        return 0;
    }

    static std::string button_names(unsigned held) {
        std::string out;
        for (int button = 0; button < 8; button++) {
            if (held & (1u << button)) {
                if (!out.empty()) out += "+";
                out += "Button" + std::to_string(button + 1);
            }
        }
        return out.empty() ? "-" : out;
    }

    void on_mouse(const report_mouse_t &report) {
        mouse_log.push_back({timer_read32(), report.x, report.y, report.v, report.h, report.buttons});

        std::vector<std::string> now;
        if (report.x < 0) now.push_back("Left");
        if (report.x > 0) now.push_back("Right");
        if (report.y < 0) now.push_back("Up");
        if (report.y > 0) now.push_back("Down");
        if (report.v > 0) now.push_back("WheelUp");
        if (report.v < 0) now.push_back("WheelDown");
        if (report.h < 0) now.push_back("WheelLeft");
        if (report.h > 0) now.push_back("WheelRight");
        for (int button = 0; button < 8; button++) {
            if (report.buttons & (1 << button)) now.push_back("Button" + std::to_string(button + 1));
        }

        current_mouse.clear();
        for (const std::string &what : now) {
            if (!current_mouse.empty()) current_mouse += "+";
            current_mouse += what;
            bool seen = false;
            for (const std::string &before : mouse_seen) {
                seen |= before == what;
            }
            if (!seen) mouse_seen.push_back(what);
        }
        if (current_mouse.empty()) current_mouse = "-";
    }

    TestDriver                                        driver;
    std::vector<std::string>                          extra_stream;
    std::vector<std::string>                          mouse_seen;
    std::string                                       current_extra = "-";
    std::string                                       current_mouse = "-";
    std::map<std::string, std::unique_ptr<KeymapKey>> keys;
    std::string                                       allowed_violation;
    uint8_t                                           previous[KEYBOARD_REPORT_KEYS] = {0};
    uint8_t                                           mods_seen                      = 0;
    uint8_t                                           last_mods                      = 0;
    std::string                                       current                        = "-";
};

}  // namespace
