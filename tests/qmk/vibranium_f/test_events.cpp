// Event-level tests: raw, timed key presses and releases through QMK's own
// decision path -- action_tapping.c, process_combo.c, Caps Word, Flow Tap,
// Chordal Hold, Permissive Hold -- with this keymap's keymap.c and config.h.
//
// The simulator in tests/sim starts from RESOLVED events ("this was a tap").
// These tests start one step earlier: a matrix position goes down at a given
// millisecond and QMK decides what it was. What comes out is the stream of HID
// keyboard reports, which a small host model turns into text.
//
// Still synthetic. Nothing here knows about switch bounce, scan rate, the USB
// stack, the real host's Compose table, or how a hand actually rolls.
//
// A few tests pin down behaviour that is NOT wanted but is what this QMK
// revision does (a misread hold, a dropped chord). They are named for what
// happens and say so in a comment, so that a change in behaviour shows up as a
// failing test rather than going unnoticed.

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
}

using testing::_;
using testing::AnyNumber;
using testing::Invoke;

namespace {

// tests/qmk/run.sh builds these tests twice. Say which build this is before
// anything runs, so that one cannot be taken for the other.
const struct WhichBuild {
    WhichBuild() {
#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
        std::puts("   Flow Tap after an adaptive key: ON, as config.h has it");
#else
        std::puts("   Flow Tap after an adaptive key: off, QMK's default (comparison build)");
#endif
    }
} which_build;

struct KeyDown {
    uint8_t key;
    uint8_t mods;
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
    }

    ~Events() {
        // Every test must end with nothing held and no half-typed Compose.
        EXPECT_EQ(last_mods, 0) << "a modifier is still down\n" << trace();
        EXPECT_STREQ(violation, "") << trace();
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

    std::string trace() const {
        std::string out = "host saw:";
        for (const KeyDown &d : downs) {
            out += " ";
            if (d.mods & MOD_MASK_CTRL) out += "C-";
            if (d.mods & MOD_MASK_SHIFT) out += "S-";
            if (d.mods & MOD_MASK_ALT) out += "A-";
            if (d.mods & MOD_MASK_GUI) out += "G-";
            out += get_keycode_string(d.key);
        }
        return out + "\n";
    }

    std::vector<KeyDown> downs;

   private:
    KeymapKey &key(const std::string &name) {
        auto found = keys.find(name);
        if (found != keys.end()) {
            return *found->second;
        }
        const uint16_t keycode = vib_keycode(name.c_str());
        for (uint8_t row = 0; row < MATRIX_ROWS; row++) {
            for (uint8_t col = 0; col < MATRIX_COLS; col++) {
                if (keycode != KC_NO && keymaps[0][row][col] == keycode) {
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

    TestDriver                                        driver;
    std::map<std::string, std::unique_ptr<KeymapKey>> keys;
    uint8_t                                           previous[KEYBOARD_REPORT_KEYS] = {0};
    uint8_t                                           mods_seen                      = 0;
    uint8_t                                           last_mods                      = 0;
};

// ---------------------------------------------------------------------------
// The starter reaches the host before anything is done to it
// ---------------------------------------------------------------------------

TEST_F(Events, a_replacement_follows_its_starter_and_erases_only_it) {
    type({"b", "a", "Magic"});

    EXPECT_EQ(text(), "bt") << trace();
    ASSERT_EQ(downs.size(), 4u) << trace();
    EXPECT_EQ(downs[0].key, KC_B);
    EXPECT_EQ(downs[1].key, KC_A);     // the starter, already on the host
    EXPECT_EQ(downs[2].key, KC_BSPC);  // then one Backspace, with nothing held
    EXPECT_EQ(downs[2].mods, 0);
    EXPECT_EQ(downs[3].key, KC_T);
}

TEST_F(Events, a_replacement_while_the_starter_is_still_physically_down) {
    tap("b");
    down("a", 30);
    down("Magic", 30);
    up("a", 20);
    up("Magic", 50);

    EXPECT_EQ(text(), "bt") << trace();
    EXPECT_EQ(count(KC_BSPC), 1);
}

TEST_F(Events, the_same_roll_after_a_pause_with_no_flow_tap_to_help) {
    tap("b");
    pause();
    down("a", 30);
    down("Magic", 30);
    up("a", 20);
    up("Magic", 50);

    EXPECT_EQ(text(), "bt") << trace();
    EXPECT_EQ(count(KC_BSPC), 1);
}

TEST_F(Events, a_replacement_with_a_compose_character_inside_it) {
    type({"b", "v", "Magic"});

    EXPECT_EQ(text(), "bión") << trace();
    EXPECT_EQ(count(KC_BSPC), 1);
    EXPECT_EQ(count(KC_APP), 1);
    for (const KeyDown &d : downs) {
        if (d.key == KC_APP) {
            EXPECT_EQ(d.mods, 0);
        }
    }
}

TEST_F(Events, a_continuation_erases_one_generated_letter_after_a_prefix) {
    type({"b", "p", "Magic", "More"});

    EXPECT_EQ(text(), "bpment") << trace();
    EXPECT_EQ(count(KC_BSPC), 1);
}

TEST_F(Events, an_append_never_sends_a_backspace) {
    type({"b", "t", "Arcane", "Space", "Magic", "d", "Arcane", "Magic"});

    EXPECT_EQ(text(), "btsch theders") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// K is half of the T+K chord, so QMK holds its press back for up to 55 ms. A
// key that is no part of the chord releases it, in order.
TEST_F(Events, a_chord_key_followed_inside_the_chord_window_keeps_its_place) {
    tap("i");
    down("k", 20);
    down("More", 30);
    up("k", 10);
    up("More", 50);

    EXPECT_EQ(text(), "inc") << trace();
}

TEST_F(Events, t_rolled_into_arcane_mid_word) {
    type({"d", "e", "u"});
    down("t", 30);
    down("Arcane", 30);
    up("t", 10);
    up("Arcane", 50);

    EXPECT_EQ(text(), "deutsch") << trace();
    EXPECT_FALSE(saw(MOD_MASK_SHIFT));
}

// ---------------------------------------------------------------------------
// A home-row starter after a pause: tap, misread hold, deliberate hold
// ---------------------------------------------------------------------------

TEST_F(Events, after_a_pause_t_rolled_into_magic_and_released_first_is_th) {
    type({"b", "a"});
    pause();
    down("t", 40);
    down("Magic", 30);
    up("t", 20);
    up("Magic", 50);

    EXPECT_EQ(text(), "bath") << trace();
    EXPECT_FALSE(saw(MOD_MASK_SHIFT));
}

// NOT WANTED, and not fixable in the keymap: with Magic pressed AND released
// inside the T press, Permissive Hold reads T as Shift. The T is lost. What the
// keymap guarantees is that nothing else happens: the "a" before it is not
// rewritten into a capital T, which is what it did before Shift closed the
// context.
TEST_F(Events, after_a_pause_magic_nested_inside_t_loses_the_t_and_rewrites_nothing) {
    type({"b", "a"});
    pause();
    down("t", 40);
    down("Magic", 30);
    up("Magic", 20);
    up("t", 50);

    EXPECT_EQ(text(), "ba") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
    EXPECT_TRUE(saw(MOD_MASK_SHIFT));  // the misread hold itself
}

TEST_F(Events, a_deliberate_t_shift_hold_never_types_or_rewrites) {
    type({"b", "a"});
    pause();
    down("t", 300);
    tap("Magic");
    tap("Arcane");
    up("t", 50);

    EXPECT_EQ(text(), "ba") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// ---------------------------------------------------------------------------
// Shift on the starter, and the next letter
// ---------------------------------------------------------------------------

TEST_F(Events, shift_on_the_starter_released_before_the_request) {
    down("a", 30);  // A held: Shift
    down("k", 30);
    up("k", 20);
    up("a", 60);
    type({"Magic", "Magic", "i"});

    EXPECT_EQ(text(), "Qui") << trace();
}

TEST_F(Events, shift_on_the_starter_then_que_and_a_lowercase_letter) {
    down("a", 30);
    down("k", 30);
    up("k", 20);
    up("a", 60);
    type({"Magic", "More", "d", "a"});

    EXPECT_EQ(text(), "Queda") << trace();
}

TEST_F(Events, shift_held_through_both_presses_of_a_continuation) {
    down("t", 30);  // T held: Shift
    down("i", 30);
    up("i", 30);
    type({"Magic", "Magic"});
    up("t", 60);
    type({"e", "s"});

    EXPECT_EQ(text(), "Ishes") << trace();
}

TEST_F(Events, shift_with_the_tk_chord_gives_qu) {
    down("a", 200);  // A held long enough to be Shift on its own
    chord("t", "k");
    up("a", 60);
    type({"Magic", "e"});

    EXPECT_EQ(text(), "Que") << trace();
}

// ---------------------------------------------------------------------------
// The key after an adaptive key, and Flow Tap
// ---------------------------------------------------------------------------

TEST_F(Events, then_typed_without_overlap) {
    type({"t", "Magic", "e", "n"});

    EXPECT_EQ(text(), "then") << trace();
    EXPECT_FALSE(saw(MOD_MASK_GUI));
}

// T, Magic, then E with N rolled inside it -- N down and up again while E is
// still held. Flow Tap settles E as a tap at once, but only if the key before
// it is a "flow tap key". By QMK's default Magic is not one; config.h's
// HD_FLOW_TAP_AFTER_ADAPTIVE makes it count.
TEST_F(Events, e_right_after_magic_with_n_rolled_inside_it) {
    type({"t", "Magic"});
    down("e", 30);
    down("n", 30);
    up("n", 20);
    up("e", 50);

#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
    EXPECT_EQ(text(), "then") << trace();
    EXPECT_FALSE(saw(MOD_MASK_GUI));
    EXPECT_EQ(commands(), 0);
#else
    // NOT WANTED: E is read as Gui and N goes out as Gui+N.
    EXPECT_EQ(text(), "th") << trace();
    EXPECT_TRUE(saw(MOD_MASK_GUI));
    EXPECT_EQ(commands(), 1);
#endif
}

// All three adaptive keys behave alike here.
TEST_F(Events, e_right_after_more_with_n_rolled_inside_it) {
    type({"i", "More"});  // ich
    down("e", 30);
    down("n", 30);
    up("n", 20);
    up("e", 50);

#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
    EXPECT_EQ(text(), "ichen") << trace();
    EXPECT_EQ(commands(), 0);
#else
    EXPECT_EQ(text(), "ich") << trace();  // NOT WANTED
    EXPECT_EQ(commands(), 1);
#endif
}

TEST_F(Events, e_right_after_arcane_with_n_rolled_inside_it) {
    type({"d", "Arcane"});  // der
    down("e", 30);
    down("n", 30);
    up("n", 20);
    up("e", 50);

#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
    EXPECT_EQ(text(), "deren") << trace();
    EXPECT_EQ(commands(), 0);
#else
    EXPECT_EQ(text(), "der") << trace();  // NOT WANTED
    EXPECT_EQ(commands(), 1);
#endif
}

// QMK's hotkey exclusion survives the switch: with Ctrl already held,
// nothing is flow-tapped, so a second modifier can still be added quickly.
TEST_F(Events, with_ctrl_held_the_key_after_magic_is_never_flow_tapped) {
    pause();
    down("i", 300);  // I held: Ctrl
    tap("Magic");    // nothing to act on
    down("e", 30);   // E held: Gui
    down("n", 30);
    up("n", 20);
    up("e", 20);
    up("i", 60);

    EXPECT_EQ(text(), "") << trace();
    ASSERT_EQ(downs.size(), 1u) << trace();
    EXPECT_EQ(downs[0].key, KC_N);
    EXPECT_EQ(downs[0].mods, MOD_BIT(KC_LCTL) | MOD_BIT(KC_LGUI));
}

// The same roll straight after an ordinary letter is safe today.
TEST_F(Events, e_right_after_a_letter_with_n_rolled_inside_it) {
    type({"t", "h"});
    down("e", 30);
    down("n", 30);
    up("n", 20);
    up("e", 50);

    EXPECT_EQ(text(), "then") << trace();
    EXPECT_FALSE(saw(MOD_MASK_GUI));
}

TEST_F(Events, a_deliberate_gui_hold_well_after_magic_still_works) {
    type({"t", "Magic"});
    idle_for(200);
    down("e", 300);
    tap("n");
    up("e", 50);

    EXPECT_EQ(text(), "th") << trace();
    EXPECT_EQ(commands(), 1);
    EXPECT_TRUE(saw(MOD_MASK_GUI));
}

// The price of the switch: a hold begun inside 150 ms of an adaptive key is
// taken for a tap -- exactly as it already is after any letter.
TEST_F(Events, a_deliberate_gui_hold_begun_right_after_magic) {
    type({"t", "Magic"});
    down("e", 300);
    tap("n");
    up("e", 50);

#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
    EXPECT_EQ(text(), "then") << trace();
    EXPECT_EQ(commands(), 0);
#else
    EXPECT_EQ(text(), "th") << trace();
    EXPECT_EQ(commands(), 1);
#endif
}

TEST_F(Events, a_deliberate_gui_hold_begun_right_after_a_letter_is_a_tap_already) {
    type({"t", "h"});
    down("e", 300);
    tap("n");
    up("e", 50);

    EXPECT_EQ(text(), "then") << trace();
    EXPECT_EQ(commands(), 0);
}

// Repeat/NAV: its tap side is F24, never a flow tap key, so the hold is safe
// straight after an adaptive key in either build. On _NAV the A key is Left.
TEST_F(Events, nav_hold_right_after_magic) {
    type({"t", "Magic"});
    down("Repeat", 30);
    down("a", 30);
    up("a", 20);
    up("Repeat", 50);

    EXPECT_EQ(text(), "th") << trace();
    EXPECT_EQ(count(KC_LEFT), 1);
}

TEST_F(Events, nav_hold_right_after_a_letter) {
    type({"t", "h"});
    down("Repeat", 30);
    down("a", 30);
    up("a", 20);
    up("Repeat", 50);

    EXPECT_EQ(text(), "th") << trace();
    EXPECT_EQ(count(KC_LEFT), 1);
}

// Space/SYM: Space IS a flow tap key. On _SYM the A key is "(".
TEST_F(Events, sym_hold_right_after_magic) {
    type({"t", "Magic"});
    down("Space", 30);
    down("a", 30);
    up("a", 20);
    up("Space", 50);

#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
    EXPECT_EQ(text(), "th a") << trace();  // the price, again
#else
    EXPECT_EQ(text(), "th(") << trace();
#endif
}

TEST_F(Events, sym_hold_right_after_a_letter_is_a_space_already) {
    type({"t", "h"});
    down("Space", 30);
    down("a", 30);
    up("a", 20);
    up("Space", 50);

    EXPECT_EQ(text(), "th a") << trace();
}

// R/NUM and O/NUM tap as letters, so they pay the same price as Space/SYM.
// On _NUM the A key is 4.
TEST_F(Events, num_hold_right_after_magic) {
    type({"t", "Magic"});
    down("r", 30);
    down("a", 30);
    up("a", 20);
    up("r", 50);

#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
    EXPECT_EQ(text(), "thra") << trace();  // the price
#else
    EXPECT_EQ(text(), "th4") << trace();
#endif
}

TEST_F(Events, num_hold_right_after_a_letter_is_a_letter_already) {
    type({"t", "h"});
    down("r", 30);
    down("a", 30);
    up("a", 20);
    up("r", 50);

    EXPECT_EQ(text(), "thra") << trace();
}

TEST_F(Events, sym_hold_after_the_flow_tap_window) {
    type({"t", "Magic"});
    idle_for(200);
    down("Space", 30);
    down("a", 30);
    up("a", 20);
    up("Space", 50);

    EXPECT_EQ(text(), "th(") << trace();
}

// ---------------------------------------------------------------------------
// Chords, then an adaptive key
// ---------------------------------------------------------------------------

TEST_F(Events, tk_released_then_magic) {
    chord("t", "k");
    tap("Magic");

    EXPECT_EQ(text(), "qu") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

TEST_F(Events, kt_released_then_more) {
    chord("k", "t");
    tap("More");

    EXPECT_EQ(text(), "que") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// A tap-only chord fires as soon as its FIRST key is released, so the second
// may still be down when the adaptive key arrives.
TEST_F(Events, tk_with_magic_pressed_after_the_first_release) {
    down("t", 10);
    down("k", 30);
    up("t", 20);
    down("Magic", 30);
    up("k", 10);
    up("Magic", 50);

    EXPECT_EQ(text(), "qu") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// NOT WANTED, and a property of tap-only chords in this QMK revision: when
// another key goes down while BOTH chord keys are still down, process_combo.c
// drops the chord ("applied on key release only") and hands T and K on as
// separate keys. The chord never resolves. Magic then finds a real, tapped K
// before it and does what it should with one: replaces it with q.
TEST_F(Events, tk_with_magic_pressed_before_either_release_is_never_a_chord) {
    down("t", 10);
    down("k", 30);
    down("Magic", 30);
    up("t", 10);
    up("k", 10);
    up("Magic", 50);

    EXPECT_EQ(text(), "tq") << trace();
    EXPECT_EQ(count(KC_T), 1);     // the T went out as a letter
    EXPECT_EQ(count(KC_K), 1);     // and so did the K
    EXPECT_EQ(count(KC_BSPC), 1);  // which Magic then replaced
}

TEST_F(Events, a_chord_that_consumed_its_keys_leaves_nothing_to_replace) {
    tap("b");
    chord("e", "o");  // v
    tap("Magic");
    chord("Esc", "a");  // k
    tap("Magic");
    chord("i", "y");  // s
    tap("Arcane");

    EXPECT_EQ(text(), "bvks") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
    EXPECT_EQ(count(KC_APP), 0);
}

// ---------------------------------------------------------------------------
// Nothing stale is ever deleted
// ---------------------------------------------------------------------------

TEST_F(Events, a_real_ctrl_v_then_magic_sends_nothing) {
    tap("b");
    pause();
    down("i", 300);  // I held: Ctrl
    tap("v");
    up("i", 60);
    type({"Magic", "More"});

    EXPECT_EQ(text(), "b") << trace();
    EXPECT_EQ(commands(), 1);  // the paste, and only it
    EXPECT_EQ(count(KC_BSPC), 0);
    EXPECT_EQ(count(KC_APP), 0);
}

TEST_F(Events, an_edit_then_magic_deletes_nothing_more) {
    type({"b", "v", "Bspc", "Magic"});

    EXPECT_EQ(text(), "b") << trace();
    EXPECT_EQ(count(KC_BSPC), 1);  // the user's own
}

TEST_F(Events, a_cursor_move_then_magic_deletes_nothing) {
    type({"b", "v"});
    down("Repeat", 30);  // NAV
    down("a", 30);       // Left
    up("a", 20);
    up("Repeat", 50);
    tap("Magic");

    EXPECT_EQ(text(), "bv") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

TEST_F(Events, a_layer_held_and_let_go_then_magic_deletes_nothing) {
    type({"b", "a"});
    down("Repeat", 300);
    up("Repeat", 60);
    tap("Magic");

    EXPECT_EQ(text(), "ba") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// ---------------------------------------------------------------------------
// Repeat, Caps Word and Compose, as HID events
// ---------------------------------------------------------------------------

TEST_F(Events, repeat_resends_a_compose_character) {
    type({"c", "Arcane", "Repeat"});

    EXPECT_EQ(text(), "çç") << trace();
    EXPECT_EQ(count(KC_APP), 2);
}

TEST_F(Events, repeat_after_a_replacement_copies_its_last_letter) {
    type({"v", "Magic", "Repeat"});

    EXPECT_EQ(text(), "iónn") << trace();
}

TEST_F(Events, caps_word_covers_the_whole_output_and_ends_at_space) {
    type({"CapsWord", "t", "Arcane", "e", "Space", "t", "Magic"});

    EXPECT_EQ(text(), "TSCHE th") << trace();
}

TEST_F(Events, caps_word_with_a_compose_replacement) {
    type({"CapsWord", "v", "Magic", "Space", "v", "Magic"});

    EXPECT_EQ(text(), "IÓN ión") << trace();
}

TEST_F(Events, the_accent_cycle) {
    type({"a", "Arcane", "Arcane", "Arcane", "n"});

    EXPECT_EQ(text(), "än") << trace();
    EXPECT_EQ(count(KC_BSPC), 3);
}

}  // namespace
