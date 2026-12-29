// Event-level tests for the Num layer, written for the NUM audit of
// 27 December 2026. The layer itself was not changed by that audit: these pin
// it as it is, so that work on other layers cannot move it unnoticed.
//
//   - the layout under both holds (R on the left inner thumb, O on the right
//     hand), and the ten positions that pass through;
//   - every key with every combination of modifiers, and the shortcut routes
//     of the audit at several speeds;
//   - the layer order: Num above Nav and Sym, below Lang, Sys and Mouse;
//   - Repeat and Reverse Repeat after every key, after nine kinds of history;
//   - Magic, More and Arcane after every key;
//   - Caps Word, numbers typed at speed, and the timing properties that
//     decide what a hurried Num hold does.
//
// A symbol typed with SHIFT and a Num key is not here: test_shift_starter.cpp
// has that.
//
// Keys carry their base-layer names whatever layer is active: "u" is the
// physical U key, which is 1 while Num is held.
//
// Still synthetic: no keyboard and no host application.

#include "events.hpp"

#include <cstring>
#include <sstream>
#include <tuple>
#include <utility>

namespace {

struct Pos {
    const char *name;   // base-layer name of the physical key
    bool        left;
    uint8_t     key;    // what Num sends there
    bool        shift;  // ... with Shift
    const char *ch;     // what a US host shows ("" for a function key)
};

// The thirty keys of the layer, as the audit lists them.
const Pos positions[] = {
    {"x", true, KC_F1, false, ""},   {"w", true, KC_F2, false, ""},   {"m", true, KC_F3, false, ""},   {"g", true, KC_F4, false, ""},   {"j", true, KC_F5, false, ""},
    {"s", true, KC_F6, false, ""},   {"c", true, KC_F7, false, ""},   {"n", true, KC_F8, false, ""},   {"t", true, KC_F9, false, ""},   {"k", true, KC_F10, false, ""},
    {"f", true, KC_F11, false, ""},  {"p", true, KC_F12, false, ""},  {"l", true, KC_F13, false, ""},  {"d", true, KC_F14, false, ""},  {"v", true, KC_F15, false, ""},
    {"Enter", false, KC_SLSH, false, "/"}, {"Esc", false, KC_7, false, "7"}, {"Period", false, KC_8, false, "8"}, {"Comma", false, KC_9, false, "9"}, {"Apostrophe", false, KC_MINS, false, "-"},
    {"Magic", false, KC_8, true, "*"},     {"a", false, KC_4, false, "4"},   {"e", false, KC_5, false, "5"},      {"i", false, KC_6, false, "6"},     {"h", false, KC_EQL, true, "+"},
    {"More", false, KC_DOT, false, "."},   {"u", false, KC_1, false, "1"},   {"o", false, KC_2, false, "2"},      {"y", false, KC_3, false, "3"},     {"b", false, KC_0, false, "0"},
};

// The physical key that types this character on the right hand of Num.
const char *pos_of(char c) {
    for (const Pos &p : positions) {
        if (!p.left && p.ch[0] == c) return p.name;
    }
    return nullptr;
}

class Num : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    // One key under a thumb that is already a hold when the key goes down.
    void under(const std::string &thumb, const std::string &name) {
        down(thumb, 300);
        settled(name);
        up(thumb, 300);
    }

    void nav(const std::string &name) { under("Repeat", name); }
    void sym(const std::string &name) { under("Space", name); }
    void num(const std::string &name) { under("r", name); }
    void repeat() { settled("Repeat"); }
    void reverse() { nav("More"); }  // NAV + More

    // HID bits: 1 Ctrl, 2 Shift, 4 Alt, 8 Gui. The home-row keys of one hand.
    static std::vector<std::string> mod_keys(uint8_t bits, bool right_hand) {
        static const char *const left_keys[4]  = {"c", "t", "s", "n"};
        static const char *const right_keys[4] = {"i", "a", "h", "e"};
        std::vector<std::string> out;
        for (int bit = 0; bit < 4; bit++) {
            if (bits & (1 << bit)) out.push_back(right_hand ? right_keys[bit] : left_keys[bit]);
        }
        return out;
    }

    // "Hold the BASE modifier before NUM": the modifiers first, from the hand
    // that does not have the target, then the Num hold, then the target.
    void chord_under(const std::string &thumb, const Pos &p, uint8_t bits) {
        const std::vector<std::string> mods = mod_keys(bits, p.left);
        for (const std::string &m : mods) down(m, 300);
        down(thumb, 300);
        settled(p.name);
        up(thumb, 300);
        for (auto it = mods.rbegin(); it != mods.rend(); ++it) up(*it, 100);
    }

    // chords(), with the two punctuation keys the fixture has no name for.
    std::string keys() const {
        std::string out = chords();
        for (const auto &swap : {std::pair<const char *, const char *>{"KC_EQL", "="}, {"KC_SCLN", ";"}, {"KC_RBRC", "]"}}) {
            for (size_t at = out.find(swap.first); at != std::string::npos; at = out.find(swap.first)) {
                out.replace(at, strlen(swap.first), swap.second);
            }
        }
        return out;
    }
};

// ---------------------------------------------------------------------------
// The layout
// ---------------------------------------------------------------------------

class NumMap : public Num, public testing::WithParamInterface<std::tuple<int, const char *>> {};

TEST_P(NumMap, the_position_sends_what_the_audit_lists) {
    const Pos        &p     = positions[std::get<0>(GetParam())];
    const std::string thumb = std::get<1>(GetParam());
    if (thumb == p.name) return;  // O under O is the hold itself

    under(thumb, p.name);

    ASSERT_EQ(downs.size(), 1u) << trace();
    EXPECT_EQ(downs[0].key, p.key) << trace();
    EXPECT_EQ(downs[0].mods, p.shift ? 2 : 0) << trace();
    EXPECT_EQ(text(), p.ch) << trace();
    EXPECT_EQ(last_report(), "-") << trace();
    EXPECT_FALSE(vib_layer_on("NUM"));
}

std::string map_name(const testing::TestParamInfo<std::tuple<int, const char *>> &info) {
    return std::string("under_") + std::get<1>(info.param) + "_" + positions[std::get<0>(info.param)].name;
}

INSTANTIATE_TEST_SUITE_P(Each, NumMap, testing::Combine(testing::Range(0, 30), testing::Values("r", "o")), map_name);

// The ten positions Num leaves alone: the extra columns and the six thumbs.
TEST_F(Num, tab_space_and_backspace_pass_through) {
    down("r", 300);
    for (const char *name : {"u", "Space", "u", "Tab", "u", "Bspc"}) settled(name);
    up("r", 300);

    EXPECT_EQ(chords(), "1 Space 1 Tab 1 Bspc") << trace();
    EXPECT_EQ(text(), "1 1\t") << trace();
}

TEST_F(Num, both_sys_keys_pass_through) {
    down("r", 300);
    down("Sys", 60);
    EXPECT_TRUE(vib_layer_on("SYS"));
    up("Sys", 60);
    EXPECT_FALSE(vib_layer_on("SYS"));

    KeymapKey right_sys(0, 8, 1, keymaps[0][1][8]);  // the Sys of the right extra column
    right_sys.press();
    idle_for(60);
    EXPECT_TRUE(vib_layer_on("SYS"));
    right_sys.release();
    idle_for(60);
    EXPECT_FALSE(vib_layer_on("SYS"));

    EXPECT_TRUE(vib_layer_on("NUM"));
    up("r", 300);
    EXPECT_EQ(reports(), "") << trace();
}

TEST_F(Num, arcane_is_still_arcane_and_the_two_right_hand_adaptive_keys_are_num_keys) {
    down("r", 300);
    for (const char *name : {"u", "Magic", "More", "u", "Arcane"}) settled(name);
    up("r", 300);

    EXPECT_EQ(text(), "1*.\xC2\xA1") << trace();  // 1 * . and an inverted exclamation mark
}

TEST_F(Num, repeat_is_still_repeat_with_num_held) {
    down("r", 300);
    for (const char *name : {"o", "Repeat", "Repeat"}) settled(name);
    up("r", 300);

    EXPECT_EQ(text(), "222") << trace();
}

TEST_F(Num, caps_word_is_still_caps_word_with_num_held) {
    down("r", 300);
    settled("CapsWord");
    settled("u");
    up("r", 300);
    for (const char *name : {"b", "Space", "b"}) settled(name);

    EXPECT_EQ(text(), "1B b") << trace();
}

// O under R is the 2 of the number pad, not a second hold.
TEST_F(Num, o_under_r_is_a_two_however_long_it_is_held) {
    down("r", 300);
    down("o", 700);
    EXPECT_EQ(last_report(), "2") << trace();
    up("r", 60);
    up("o", 60);

    EXPECT_EQ(text(), "2") << trace();
}

TEST_F(Num, an_empty_hold_of_either_key_types_nothing) {
    down("r", 300);
    up("r", 300);
    down("o", 300);
    up("o", 300);

    EXPECT_EQ(reports(), "") << trace();
}

// ---------------------------------------------------------------------------
// Modifiers
// ---------------------------------------------------------------------------

// Thirty keys with each of the sixteen modifier states, and the left half
// again under O.
class NumMods : public Num, public testing::WithParamInterface<std::tuple<int, int, const char *>> {};

TEST_P(NumMods, the_chord_is_the_modifiers_and_the_num_key) {
    const Pos        &p     = positions[std::get<0>(GetParam())];
    const uint8_t     bits  = static_cast<uint8_t>(std::get<1>(GetParam()));
    const std::string thumb = std::get<2>(GetParam());

    chord_under(thumb, p, bits);

    ASSERT_EQ(downs.size(), 1u) << trace();
    EXPECT_EQ(downs[0].key, p.key) << trace();
    EXPECT_EQ(downs[0].mods, bits | (p.shift ? 2 : 0)) << trace();
    EXPECT_EQ(last_report(), "-") << trace();
    EXPECT_FALSE(vib_layer_on("NUM"));
}

std::string mods_name(const testing::TestParamInfo<std::tuple<int, int, const char *>> &info) {
    static const char *const names[16] = {"plain", "ctrl", "shift", "ctrl_shift", "alt", "ctrl_alt", "shift_alt", "ctrl_shift_alt", "gui", "ctrl_gui", "shift_gui", "ctrl_shift_gui", "alt_gui", "ctrl_alt_gui", "shift_alt_gui", "all_four"};
    return std::string(names[std::get<1>(info.param)]) + "_" + positions[std::get<0>(info.param)].name;
}

INSTANTIATE_TEST_SUITE_P(UnderR, NumMods, testing::Combine(testing::Range(0, 30), testing::Range(0, 16), testing::Values("r")), mods_name);
INSTANTIATE_TEST_SUITE_P(UnderO, NumMods, testing::Combine(testing::Range(0, 15), testing::Range(0, 16), testing::Values("o")), mods_name);

// The routes of the audit: modifier, then the Num hold, then the target, at
// four speeds and in both release orders.
struct Route {
    const char *label;
    const char *mod;
    const char *thumb;
    const char *target;
    const char *chord;    // what it is meant to send
    const char *letters;  // what it sends when hurried, or nullptr: the chord at every speed
};

void PrintTo(const Route &route, std::ostream *os) {
    *os << route.label;
}

const Route routes[] = {
    // The modifier on the hand that does not press the target: every speed.
    {"ctrl_2_by_c_r_o", "c", "r", "o", "Ctrl+2", nullptr},
    {"gui_5_by_n_r_e", "n", "r", "e", "Gui+5", nullptr},
    {"shift_f3_by_a_o_m", "a", "o", "m", "Shift+F3", nullptr},
    {"shift_f3_by_a_r_m", "a", "r", "m", "Shift+F3", nullptr},
    {"ctrl_f5_by_i_o_j", "i", "o", "j", "Ctrl+F5", nullptr},
    {"alt_f4_by_h_o_g", "h", "o", "g", "Alt+F4", nullptr},
    {"gui_f8_by_e_r_n", "e", "r", "n", "Gui+F8", nullptr},
    {"ctrl_f5_by_i_r_j", "i", "r", "j", "Ctrl+F5", nullptr},
    {"shift_1_by_t_r_u", "t", "r", "u", "Shift+1", nullptr},
    // Modifier and target on ONE hand. Chordal Hold reads a home-row key
    // followed by a key of its own hand as a letter, so hurried these are
    // three letters. Once the modifier has been down for the tapping term it
    // is a modifier whatever follows. Not a wish; the price of home-row mods
    // that do not misfire in ordinary typing.
    {"ctrl_f5_by_c_o_j_on_one_hand", "c", "o", "j", "Ctrl+F5", "C O J"},
    {"ctrl_f5_by_c_r_j_on_one_hand", "c", "r", "j", "Ctrl+F5", "C R J"},
    {"alt_f4_by_s_o_g_on_one_hand", "s", "o", "g", "Alt+F4", "S O G"},
    {"shift_f3_by_t_r_m_on_one_hand", "t", "r", "m", "Shift+F3", "T R M"},
    {"shift_f3_by_t_o_m_on_one_hand", "t", "o", "m", "Shift+F3", "T O M"},
    {"shift_1_by_a_r_u_on_one_hand", "a", "r", "u", "Shift+1", "A R U"},
};

class NumRoutes : public Num, public testing::WithParamInterface<std::tuple<Route, int, bool>> {};

TEST_P(NumRoutes, the_route_sends_its_chord) {
    const Route &r          = std::get<0>(GetParam());
    const int    step       = std::get<1>(GetParam());  // milliseconds between the three presses
    const bool   num_first  = std::get<2>(GetParam());  // which of the two holds is let go first

    pause();
    down(r.mod, step);
    down(r.thumb, step);
    tap(r.target);
    up(num_first ? r.thumb : r.mod, 30);
    up(num_first ? r.mod : r.thumb, 60);

    // The modifier is settled by time alone once it has been down for the
    // tapping term when the target arrives: two steps.
    const bool hurried = 2 * step < TAPPING_TERM;
    EXPECT_EQ(chords(), (r.letters != nullptr && hurried) ? r.letters : r.chord) << trace();
    EXPECT_EQ(last_report(), "-") << trace();
    EXPECT_FALSE(vib_layer_on("NUM"));
}

std::string routes_name(const testing::TestParamInfo<std::tuple<Route, int, bool>> &info) {
    return std::string(std::get<0>(info.param).label) + "_" + std::to_string(std::get<1>(info.param)) + "ms_" + (std::get<2>(info.param) ? "num_up_first" : "mod_up_first");
}

INSTANTIATE_TEST_SUITE_P(Each, NumRoutes, testing::Combine(testing::ValuesIn(routes), testing::Values(30, 80, 150, 260), testing::Bool()), routes_name);

// ---------------------------------------------------------------------------
// Layer order
// ---------------------------------------------------------------------------

// Num lies above Nav: with both held, the Num key wins, in either order.
TEST_F(Num, num_wins_over_nav_and_nav_is_back_when_num_is_let_go) {
    down("Repeat", 300);
    down("r", 300);
    for (const char *name : {"a", "More", "k"}) settled(name);
    up("r", 60);
    settled("a");  // Nav again: Left
    up("Repeat", 300);

    EXPECT_EQ(chords(), "4 . F10 Left") << trace();
}

TEST_F(Num, num_first_then_nav_is_still_num) {
    down("r", 300);
    down("Repeat", 300);
    EXPECT_TRUE(vib_layer_on("NAV"));
    settled("a");
    settled("More");
    up("Repeat", 60);
    up("r", 300);

    EXPECT_EQ(chords(), "4 .") << trace();
}

// And above Sym: K is F10 with both held, the equals sign once Num is let go.
TEST_F(Num, num_wins_over_sym_and_sym_is_back_when_num_is_let_go) {
    down("Space", 300);
    down("r", 300);
    settled("k");
    settled("a");
    up("r", 60);
    settled("k");
    up("Space", 300);

    EXPECT_EQ(keys(), "F10 4 =") << trace();
}

TEST_F(Num, num_first_then_sym_is_still_num) {
    down("r", 300);
    down("Space", 300);
    EXPECT_TRUE(vib_layer_on("SYM"));
    settled("k");
    settled("a");
    up("Space", 60);
    up("r", 300);

    EXPECT_EQ(chords(), "F10 4") << trace();
}

// R opens Num from Nav and from Sym. O does not: it is a key of those layers.
TEST_F(Num, o_is_word_right_on_nav_and_a_closing_brace_on_sym) {
    down("Repeat", 300);
    down("o", 300);
    EXPECT_FALSE(vib_layer_on("NUM"));
    up("o", 60);
    up("Repeat", 300);

    down("Space", 300);
    down("o", 300);
    EXPECT_FALSE(vib_layer_on("NUM"));
    up("o", 60);
    up("Space", 300);

    EXPECT_EQ(keys(), "Ctrl+Right Shift+]") << trace();
}

// Lang lies above Num. Its one-shot gives one character and Num is back; the
// two left columns Lang leaves empty are Num's function keys.
TEST_F(Num, lang_wins_over_num_for_one_key) {
    down("r", 300);
    settled("Lang");
    settled("Enter");  // a-acute on Lang
    settled("Enter");  // the slash of Num again
    settled("Lang");
    settled("x");      // empty on Lang: Num's F1
    up("r", 300);

    EXPECT_EQ(chords(), "Compose ' A / F1") << trace();
    EXPECT_EQ(text(), "\xC3\xA1/") << trace();
}

// Mouse lies above Num. With the mode on, the right hand is mouse keys but
// for the three positions Mouse leaves empty; the left hand is untouched.
// (Four until MOUSE v1.1: Comma, the 9, scrolls right now.)
TEST_F(Num, mouse_mode_leaves_three_keys_of_the_right_hand) {
    down("Sys", 30);
    tap("j");  // Mouse on
    up("Sys", 30);
    ASSERT_TRUE(vib_layer_on("MOUSE"));

    down("r", 300);
    for (const char *name : {"Enter", "Esc", "Period", "Comma", "Apostrophe", "Magic", "a", "e", "i", "h", "More", "u", "o", "y", "b"}) settled(name);
    settled("x");
    settled("g");
    up("r", 300);

    EXPECT_EQ(chords(), "Minus . 0 F1 F4") << trace();

    tap("j");  // Mouse off
    EXPECT_FALSE(vib_layer_on("MOUSE"));
}

// The QWERTY rescue layer has no Num hold: its R position is Nav and its O
// position a comma.
TEST_F(Num, qwerty_has_no_num) {
    vib_default_layer("QWERTY");

    down("r", 300);
    EXPECT_TRUE(vib_layer_on("NAV"));
    EXPECT_FALSE(vib_layer_on("NUM"));
    up("r", 300);

    down("o", 300);
    EXPECT_FALSE(vib_layer_on("NUM"));
    up("o", 300);

    EXPECT_EQ(chords(), ",") << trace();
}

// ---------------------------------------------------------------------------
// Repeat and Reverse Repeat
// ---------------------------------------------------------------------------

// The row the audit asked about: the archived firmware gave "x+x".
TEST_F(Num, plus_then_repeat_is_plus_again) {
    settled("x");
    pause();
    num("h");
    repeat();

    EXPECT_EQ(text(), "x++") << trace();
}

TEST_F(Num, plus_then_repeat_at_typing_speed) {
    tap("x");
    pause();
    down("r", 30);
    tap("h");
    up("r", 60);
    tap("Repeat");

    EXPECT_EQ(text(), "x++") << trace();
}

// Every key, after nine kinds of history: the key, then Repeat, then NAV+More.
//   - a character of the right hand is repeated, and has no opposite;
//   - F3 is repeated, and its opposite is Shift+F3;
//   - any other function key makes Repeat and Reverse silent. They do not
//     reach back to what came before it.
const char *const histories[] = {"nothing", "a_letter", "an_arcane_character", "delete", "cut", "paste", "undo", "f3", "the_window_switcher"};

class NumHistories : public Num, public testing::WithParamInterface<std::tuple<int, int>> {
   public:
    void history(const std::string &h) {
        if (h == "a_letter") {
            settled("b");
        } else if (h == "an_arcane_character") {
            settled("a");
            settled("Arcane");
        } else if (h == "delete") {
            nav("h");
        } else if (h == "cut") {
            nav("x");
        } else if (h == "paste") {
            nav("g");
        } else if (h == "undo") {
            nav("w");
        } else if (h == "f3") {
            num("m");
        } else if (h == "the_window_switcher") {
            nav("f");
        }
    }
};

TEST_P(NumHistories, the_key_then_repeat_then_reverse) {
    const Pos &p = positions[std::get<0>(GetParam())];
    history(histories[std::get<1>(GetParam())]);

    forget();
    num(p.name);
    ASSERT_EQ(downs.size(), 1u) << trace();
    EXPECT_EQ(downs[0].key, p.key) << trace();

    forget();
    repeat();
    if (!p.left || p.key == KC_F3) {
        ASSERT_EQ(downs.size(), 1u) << "Repeat did not send the key again\n" << trace();
        EXPECT_EQ(downs[0].key, p.key) << trace();
        EXPECT_EQ(downs[0].mods, p.shift ? 2 : 0) << trace();
    } else {
        EXPECT_EQ(reports(), "") << "Repeat sent something after a function key\n" << trace();
    }

    forget();
    reverse();
    if (p.key == KC_F3) {
        EXPECT_EQ(chords(), "Shift+F3") << trace();
    } else {
        EXPECT_EQ(reports(), "") << trace();
    }
    EXPECT_EQ(last_report(), "-") << trace();
}

std::string histories_name(const testing::TestParamInfo<std::tuple<int, int>> &info) {
    return std::string(positions[std::get<0>(info.param)].name) + "_after_" + histories[std::get<1>(info.param)];
}

INSTANTIATE_TEST_SUITE_P(Each, NumHistories, testing::Combine(testing::Range(0, 30), testing::Range(0, 9)), histories_name);

TEST_F(Num, f3_survives_leaving_num_under_either_hold) {
    num("m");
    repeat();
    reverse();
    under("o", "m");
    repeat();
    reverse();

    EXPECT_EQ(chords(), "F3 F3 Shift+F3 F3 F3 Shift+F3") << trace();
}

TEST_F(Num, starting_from_shift_f3) {
    down("a", 300);
    num("m");
    up("a", 300);
    repeat();
    reverse();

    EXPECT_EQ(chords(), "Shift+F3 Shift+F3 F3") << trace();
}

TEST_F(Num, reverse_leaves_the_command_in_repeat) {
    num("m");
    reverse();
    repeat();
    reverse();
    repeat();

    EXPECT_EQ(chords(), "F3 Shift+F3 F3 Shift+F3 F3") << trace();
}

// Not the Delete from before the function key.
TEST_F(Num, delete_then_f5_then_repeat_sends_nothing_more) {
    settled("b");
    settled("b");
    nav("h");
    num("j");
    repeat();
    reverse();

    EXPECT_EQ(chords(), "B B Del F5") << trace();
}

TEST_F(Num, a_function_key_is_repeated_by_tapping_it_again) {
    down("r", 300);
    settled("j");
    settled("j");
    up("r", 300);

    EXPECT_EQ(chords(), "F5 F5") << trace();
}

TEST_F(Num, a_function_key_cancels_a_reversal) {
    nav("a");  // Left
    num("j");  // F5
    reverse();

    EXPECT_EQ(chords(), "Left F5") << trace();
}

// A shortcut is repeated as the shortcut it was.
TEST_F(Num, ctrl_with_a_digit_is_repeated_with_its_ctrl) {
    down("c", 300);
    num("o");
    up("c", 300);
    repeat();

    EXPECT_EQ(chords(), "Ctrl+2 Ctrl+2") << trace();
}

// Not twice: F4 is one of the keys Repeat does not remember.
TEST_F(Num, alt_f4_is_not_repeated) {
    down("h", 300);
    num("g");
    up("h", 300);
    repeat();

    EXPECT_EQ(chords(), "Alt+F4") << trace();
}

// A Shift that is down when Repeat is tapped is added to a Num character, as
// QMK's own Repeat does it. (Only Period, Comma and Apostrophe on the base
// layer set it aside: they choose their character by Shift.)
TEST_F(Num, shift_held_at_repeat_is_added_to_a_num_character) {
    num("More");
    down("t", 300);
    settled("Repeat");
    up("t", 300);

    EXPECT_EQ(text(), ".>") << trace();
}

// The 32 commands that have a reverse, then an empty hold of either Num key:
// Repeat and Reverse are as they were.
struct Reversible {
    const char *label;
    const char *layer;  // "NAV" or "NUM"
    const char *mods;   // keys held with it, "+"-separated, or ""
    const char *key;
    const char *sends;
    const char *opposite;
};

void PrintTo(const Reversible &r, std::ostream *os) {
    *os << r.label;
}

const Reversible reversibles[] = {
    {"left", "NAV", "", "a", "Left", "Right"},
    {"shift_left", "NAV", "t", "a", "Shift+Left", "Shift+Right"},
    {"ctrl_left", "NAV", "c", "a", "Ctrl+Left", "Ctrl+Right"},
    {"ctrl_shift_left", "NAV", "c+t", "a", "Ctrl+Shift+Left", "Ctrl+Shift+Right"},
    {"right", "NAV", "", "i", "Right", "Left"},
    {"shift_right", "NAV", "t", "i", "Shift+Right", "Shift+Left"},
    {"ctrl_right", "NAV", "c", "i", "Ctrl+Right", "Ctrl+Left"},
    {"ctrl_shift_right", "NAV", "c+t", "i", "Ctrl+Shift+Right", "Ctrl+Shift+Left"},
    {"up", "NAV", "", "Period", "Up", "Down"},
    {"shift_up", "NAV", "t", "Period", "Shift+Up", "Shift+Down"},
    {"ctrl_up", "NAV", "c", "Period", "Ctrl+Up", "Ctrl+Down"},
    {"ctrl_shift_up", "NAV", "c+t", "Period", "Ctrl+Shift+Up", "Ctrl+Shift+Down"},
    {"down", "NAV", "", "e", "Down", "Up"},
    {"shift_down", "NAV", "t", "e", "Shift+Down", "Shift+Up"},
    {"ctrl_down", "NAV", "c", "e", "Ctrl+Down", "Ctrl+Up"},
    {"ctrl_shift_down", "NAV", "c+t", "e", "Ctrl+Shift+Down", "Ctrl+Shift+Up"},
    {"home", "NAV", "", "Esc", "Home", "End"},
    {"shift_home", "NAV", "t", "Esc", "Shift+Home", "Shift+End"},
    {"ctrl_home", "NAV", "c", "Esc", "Ctrl+Home", "Ctrl+End"},
    {"ctrl_shift_home", "NAV", "c+t", "Esc", "Ctrl+Shift+Home", "Ctrl+Shift+End"},
    {"end", "NAV", "", "Comma", "End", "Home"},
    {"shift_end", "NAV", "t", "Comma", "Shift+End", "Shift+Home"},
    {"ctrl_end", "NAV", "c", "Comma", "Ctrl+End", "Ctrl+Home"},
    {"ctrl_shift_end", "NAV", "c+t", "Comma", "Ctrl+Shift+End", "Ctrl+Shift+Home"},
    {"page_up", "NAV", "", "Enter", "PgUp", "PgDn"},
    {"shift_page_up", "NAV", "t", "Enter", "Shift+PgUp", "Shift+PgDn"},
    {"page_down", "NAV", "", "Magic", "PgDn", "PgUp"},
    {"shift_page_down", "NAV", "t", "Magic", "Shift+PgDn", "Shift+PgUp"},
    {"f3", "NUM", "", "m", "F3", "Shift+F3"},
    {"shift_f3", "NUM", "a", "m", "Shift+F3", "F3"},
    {"ctrl_tab", "NAV", "", "d", "Ctrl+Tab", "Ctrl+Shift+Tab"},
    {"ctrl_shift_tab", "NAV", "", "l", "Ctrl+Shift+Tab", "Ctrl+Tab"},
};

class NumEmptyHold : public Num, public testing::WithParamInterface<std::tuple<Reversible, const char *>> {};

TEST_P(NumEmptyHold, the_command_is_still_there_for_repeat_and_reverse) {
    const Reversible &c     = std::get<0>(GetParam());
    const std::string thumb = std::get<1>(GetParam());

    std::vector<std::string> mods;
    std::stringstream        in(c.mods);
    for (std::string part; std::getline(in, part, '+');) mods.push_back(part);

    if (std::string(c.layer) == "NUM") {
        for (const std::string &m : mods) down(m, 300);  // a base-layer modifier goes down before Num
        num(c.key);
        for (const std::string &m : mods) up(m, 300);
    } else {
        down("Repeat", 300);
        for (const std::string &m : mods) down(m, 60);  // the plain modifiers of the Nav layer
        settled(c.key);
        for (const std::string &m : mods) up(m, 60);
        up("Repeat", 300);
    }
    ASSERT_EQ(chords(), c.sends) << trace();

    down(thumb, 300);
    EXPECT_TRUE(vib_layer_on("NUM"));
    up(thumb, 300);

    forget();
    repeat();
    EXPECT_EQ(chords(), c.sends) << "Repeat after the empty hold\n" << trace();

    forget();
    reverse();
    EXPECT_EQ(chords(), c.opposite) << "Reverse after the empty hold\n" << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

std::string empty_hold_name(const testing::TestParamInfo<std::tuple<Reversible, const char *>> &info) {
    return std::string(std::get<0>(info.param).label) + "_then_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, NumEmptyHold, testing::Combine(testing::ValuesIn(reversibles), testing::Values("r", "o")), empty_hold_name);

// ---------------------------------------------------------------------------
// Magic, More and Arcane
// ---------------------------------------------------------------------------

// Every key, Num let go, then each adaptive key. Six pairs have a rule; every
// other pair sends nothing at all.
struct Rule {
    const char *ch;
    const char *adaptive;
    const char *result;
};

const Rule rules[] = {
    {"/", "Magic", "/*"}, {"-", "Magic", "->"}, {"*", "Magic", "*/"}, {".", "Magic", "./"}, {".", "Arcane", "\xC2\xB7"}, {"1", "Arcane", "\xC2\xA1"},
};

class NumAdaptive : public Num, public testing::WithParamInterface<std::tuple<int, const char *, const char *>> {};

TEST_P(NumAdaptive, after_the_key_with_num_let_go) {
    const Pos        &p        = positions[std::get<0>(GetParam())];
    const std::string adaptive = std::get<1>(GetParam());
    const std::string thumb    = std::get<2>(GetParam());
    if (thumb == p.name) return;

    under(thumb, p.name);
    EXPECT_EQ(text(), p.ch) << trace();
    forget();
    settled(adaptive);

    const char *want = nullptr;
    for (const Rule &r : rules) {
        if (std::string(r.ch) == p.ch && adaptive == r.adaptive) want = r.result;
    }
    if (want != nullptr) {
        EXPECT_EQ(text(), want) << trace();
    } else {
        EXPECT_EQ(reports(), "") << trace();
        EXPECT_EQ(text(), p.ch) << trace();
    }
}

std::string adaptive_name(const testing::TestParamInfo<std::tuple<int, const char *, const char *>> &info) {
    return std::string(positions[std::get<0>(info.param)].name) + "_under_" + std::get<2>(info.param) + "_then_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, NumAdaptive, testing::Combine(testing::Range(0, 30), testing::Values("Magic", "More", "Arcane"), testing::Values("r", "o")), adaptive_name);

// The five keys that start a rule, typed as a COMMAND -- with any of Ctrl, Alt
// and Gui, with and without Shift -- start nothing.
const int starters[] = {15, 19, 20, 25, 26};  // / - * . 1

class NumSilent : public Num, public testing::WithParamInterface<std::tuple<int, int, bool, const char *>> {};

TEST_P(NumSilent, an_adaptive_key_after_a_command_sends_nothing) {
    const Pos    &p     = positions[std::get<0>(GetParam())];
    const int     cag   = std::get<1>(GetParam());
    const bool    shift = std::get<2>(GetParam());
    const uint8_t bits  = static_cast<uint8_t>(((cag & 1) ? 1 : 0) | ((cag & 2) ? 4 : 0) | ((cag & 4) ? 8 : 0) | (shift ? 2 : 0));

    chord_under("r", p, bits);
    ASSERT_EQ(downs.size(), 1u) << trace();
    forget();
    settled(std::get<3>(GetParam()));

    EXPECT_EQ(reports(), "") << trace();
}

std::string silent_name(const testing::TestParamInfo<std::tuple<int, int, bool, const char *>> &info) {
    static const char *const names[8] = {"", "ctrl", "alt", "ctrl_alt", "gui", "ctrl_gui", "alt_gui", "ctrl_alt_gui"};
    return std::string(names[std::get<1>(info.param)]) + (std::get<2>(info.param) ? "_shift_" : "_") + positions[std::get<0>(info.param)].name + "_then_" + std::get<3>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, NumSilent, testing::Combine(testing::ValuesIn(starters), testing::Range(1, 8), testing::Bool(), testing::Values("Magic", "More", "Arcane")), silent_name);

TEST_F(Num, a_tapped_r_is_still_a_starter) {
    settled("r");
    settled("Magic");

    EXPECT_EQ(text(), "rs") << trace();
}

TEST_F(Num, a_tapped_o_is_still_a_starter) {
    settled("o");
    settled("Arcane");

    EXPECT_EQ(text(), "\xC3\xB3") << trace();  // o-acute
}

// A hold types nothing, so it starts nothing, and it closes what was open.
TEST_F(Num, an_empty_hold_closes_the_context) {
    settled("t");
    down("r", 300);
    up("r", 300);
    settled("Magic");
    settled("t");
    down("o", 300);
    up("o", 300);
    settled("Arcane");

    EXPECT_EQ(text(), "tt") << trace();
}

// ---------------------------------------------------------------------------
// Caps Word
// ---------------------------------------------------------------------------

TEST_F(Num, caps_word_goes_on_through_digits) {
    settled("CapsWord");
    settled("b");
    down("r", 300);
    settled("u");
    settled("o");
    up("r", 300);
    for (const char *name : {"b", "Space", "b"}) settled(name);

    EXPECT_EQ(text(), "B12B b") << trace();
}

// The minus is an underscore inside Caps Word, and so is its Repeat. The
// archived firmware gave "B_-B".
TEST_F(Num, caps_word_makes_the_minus_an_underscore_and_repeat_copies_it) {
    settled("CapsWord");
    settled("b");
    num("Apostrophe");
    repeat();
    for (const char *name : {"b", "Space", "b"}) settled(name);

    EXPECT_EQ(text(), "B__B b") << trace();
}

struct Ender {
    const char *label;
    const char *key;
    const char *text;
};

void PrintTo(const Ender &ender, std::ostream *os) {
    *os << ender.label;
}

class NumCapsWordEnds : public Num, public testing::WithParamInterface<Ender> {};

TEST_P(NumCapsWordEnds, the_key_ends_the_word) {
    settled("CapsWord");
    settled("b");
    num(GetParam().key);
    settled("b");

    EXPECT_EQ(text(), GetParam().text) << trace();
}

INSTANTIATE_TEST_SUITE_P(Each, NumCapsWordEnds, testing::Values(Ender{"the_period", "More", "B.b"}, Ender{"the_slash", "Enter", "B/b"}, Ender{"the_star", "Magic", "B*b"}, Ender{"the_plus", "h", "B+b"}, Ender{"a_function_key", "m", "Bb"}), [](const testing::TestParamInfo<Ender> &info) { return std::string(info.param.label); });

TEST_F(Num, caps_word_then_one_then_arcane) {
    settled("CapsWord");
    settled("b");
    num("u");
    settled("Arcane");
    settled("b");
    settled("Space");

    EXPECT_EQ(text(), "B\xC2\xA1" "B ") << trace();
}

TEST_F(Num, caps_word_capitalises_a_tapped_r_and_a_tapped_o) {
    for (const char *name : {"CapsWord", "r", "o", "Space"}) settled(name);

    EXPECT_EQ(text(), "RO ") << trace();
}

// ---------------------------------------------------------------------------
// Numbers as they are typed
// ---------------------------------------------------------------------------

const char *const samples[] = {"8080", "1000", "0-0", "1.1", "192.168.1.1", "0.0", "4*7/2+5", "127.0.0.1", "22", "3.14159", "2+3", "41", "14", "52", "25", "63", "74", "85", "96", "1234567890"};

// Four ways of typing each: R settled or pressed 30 ms before the first key,
// and the keys tapped one after the other or rolled, each going down before
// the one before it comes up.
class NumText : public Num, public testing::WithParamInterface<std::tuple<int, int>> {};

TEST_P(NumText, the_number_comes_out) {
    const std::string s    = samples[std::get<0>(GetParam())];
    const int         mode = std::get<1>(GetParam());

    pause();
    down("r", (mode & 1) ? 30 : 300);
    if (mode & 2) {
        for (size_t i = 0; i < s.size(); i++) {
            if (i > 0 && s[i] == s[i - 1]) {
                up(pos_of(s[i - 1]), 25);  // one key cannot overlap itself
                down(pos_of(s[i]), 40);
            } else {
                down(pos_of(s[i]), 60);
                if (i > 0) up(pos_of(s[i - 1]), 25);
            }
        }
        up(pos_of(s.back()), 40);
    } else {
        for (char c : s) tap(pos_of(c));
    }
    up("r", 60);

    EXPECT_EQ(text(), s) << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

std::string text_name(const testing::TestParamInfo<std::tuple<int, int>> &info) {
    static const char *const modes[] = {"settled_tapped", "at_once_tapped", "settled_rolled", "at_once_rolled"};
    return "sample_" + std::to_string(std::get<0>(info.param)) + "_" + modes[std::get<1>(info.param)];
}

INSTANTIATE_TEST_SUITE_P(Each, NumText, testing::Combine(testing::Range(0, 20), testing::Range(0, 4)), text_name);

// The characters Num does not have, fetched from where they are, at speed.
TEST_F(Num, a_decimal_comma_from_the_base_layer) {
    pause();
    down("r", 30);
    tap("u");
    up("r", 20);
    down("Comma", 40);
    up("Comma", 20);
    down("r", 30);
    tap("o");
    tap("e");
    up("r", 60);

    EXPECT_EQ(text(), "1,25") << trace();
}

TEST_F(Num, a_colon_from_sym_between_two_num_holds) {
    pause();
    down("r", 30);
    tap("u");
    tap("b");
    up("r", 20);
    down("Space", 30);
    tap("d");
    up("Space", 20);
    down("r", 30);
    tap("y");
    tap("b");
    up("r", 60);

    EXPECT_EQ(text(), "10:30") << trace();
}

TEST_F(Num, an_equals_sign_from_sym_between_two_num_holds) {
    pause();
    down("r", 30);
    tap("o");
    tap("h");
    tap("y");
    up("r", 20);
    down("Space", 30);
    tap("k");
    up("Space", 20);
    down("r", 30);
    tap("e");
    up("r", 60);

    EXPECT_EQ(text(), "2+3=5") << trace();
}

TEST_F(Num, java_equals_three_semicolon) {
    sym("k");
    settled("Space");
    num("y");
    sym("v");

    EXPECT_EQ(text(), "= 3;") << trace();
}

TEST_F(Num, a_port_after_a_colon) {
    sym("d");
    down("r", 300);
    for (const char *name : {"Period", "b", "Period", "b"}) settled(name);
    up("r", 300);

    EXPECT_EQ(text(), ":8080") << trace();
}

// "10j" needs R let go before the j: J under Num is F5.
TEST_F(Num, a_vim_count_needs_num_let_go_before_the_letter) {
    down("r", 300);
    settled("u");
    settled("b");
    up("r", 300);
    settled("j");
    EXPECT_EQ(text(), "10j") << trace();

    forget();
    down("r", 300);
    for (const char *name : {"u", "b", "j"}) settled(name);
    up("r", 300);
    EXPECT_EQ(chords(), "1 0 F5") << trace();
}

TEST_F(Num, a_slash_and_repeat_is_two_slashes) {
    num("Enter");
    repeat();

    EXPECT_EQ(text(), "//") << trace();
}

// ---------------------------------------------------------------------------
// What a hurried Num hold does
// ---------------------------------------------------------------------------
// Properties of the tap-hold settings, pinned here because they decide what
// the layer does at speed. None of them is a wish, and none is new.

// Let go before the key it was meant for, inside the tapping term, the hold
// is a tap. The same holds for Nav.
TEST_F(Num, r_released_before_the_key_inside_the_tapping_term_is_two_letters) {
    pause();
    down("r", 30);
    down("a", 30);
    up("r", 20);
    up("a", 60);

    EXPECT_EQ(text(), "ra") << trace();
}

TEST_F(Num, o_released_before_the_key_inside_the_tapping_term_is_two_letters) {
    pause();
    down("o", 30);
    down("m", 30);
    up("o", 20);
    up("m", 60);

    EXPECT_EQ(text(), "om") << trace();
}

TEST_F(Num, the_key_released_first_makes_it_a_hold_at_once) {
    pause();
    down("r", 30);
    down("a", 30);
    up("a", 20);
    up("r", 60);

    EXPECT_EQ(text(), "4") << trace();
}

// Once the hold is settled the order of the releases does not matter, and a
// key that is still down when Num goes is released as the key it was.
TEST_F(Num, a_settled_hold_released_before_the_key) {
    down("r", 300);
    down("a", 40);
    up("r", 40);
    up("a", 60);
    tap("a");

    EXPECT_EQ(text(), "4a") << trace();
}

TEST_F(Num, a_function_key_still_down_when_num_goes_is_released_as_itself) {
    down("r", 300);
    down("j", 40);
    up("r", 40);
    EXPECT_EQ(last_report(), "F5") << trace();
    up("j", 60);
    EXPECT_EQ(last_report(), "-") << trace();
}

// O is a letter of the right hand. With a key of its own hand inside the
// tapping term it is that letter (Chordal Hold); with a key of the left hand
// it is Num at once, which is what it is for.
TEST_F(Num, o_with_a_key_of_its_own_hand_is_two_letters) {
    pause();
    down("o", 30);
    tap("a");
    up("o", 60);

    EXPECT_EQ(text(), "oa") << trace();
}

TEST_F(Num, o_with_a_key_of_the_other_hand_is_num_at_once) {
    pause();
    down("o", 30);
    tap("j");
    up("o", 60);

    EXPECT_EQ(chords(), "F5") << trace();
}

// QMK's layer keys do not count each other: with both Num keys held, letting
// either go ends Num. (Only O first can do it; under R, O is a 2.)
TEST_F(Num, with_both_num_keys_held_letting_either_go_ends_num) {
    down("o", 300);
    down("r", 300);
    up("o", 60);
    EXPECT_FALSE(vib_layer_on("NUM"));
    settled("a");
    up("r", 300);

    EXPECT_EQ(text(), "a") << trace();
}

// Before QMK has decided that the thumb is a hold, two keys of one finger
// pressed together are still the base layer's chord. Nav has the same with
// T and K. One finger does not type two digits 10 ms apart; a deliberate
// double press right after the thumb is the only way to meet this.
TEST_F(Num, two_keys_together_before_the_hold_is_decided_are_still_a_chord) {
    pause();
    down("r", 30);
    down("a", 10);
    down("u", 30);
    up("a", 10);
    up("u", 30);
    up("r", 60);

    EXPECT_EQ(text(), "f") << trace();
}

TEST_F(Num, two_keys_together_once_the_hold_is_decided_are_two_digits) {
    pause();
    down("r", 300);
    down("a", 10);
    down("u", 30);
    up("a", 10);
    up("u", 30);
    up("r", 60);

    EXPECT_EQ(text(), "41") << trace();
}

// Flow Tap. A tap-hold key pressed less than FLOW_TAP_TERM after a typing key
// was last touched -- pressed or let go -- is a tap at once. "Typing key" is
// QMK's list: letters, Space, and the plain period, comma, semicolon and
// slash. So it counts the period and the slash of Num, and it does not count
// a digit, nor the base layer's Period key, which is a key of this keymap's
// own. Pressing the SAME tap-hold key again is exempt.
//
// (After Magic, More and Arcane: Events.num_hold_right_after_magic.)
struct Flow {
    const char *label;
    const char *before;  // "b", "Space", "Period", "num_period", "num_one" or "r"
    const char *thumb;
    const char *hurried;  // the hold begun 60 ms after the key before it was let go
    const char *waited;   // ... 160 ms after
};

void PrintTo(const Flow &flow, std::ostream *os) {
    *os << flow.label;
}

const Flow flows[] = {
    {"a_letter_then_r", "b", "r", "B R A", "B 4"},
    {"a_letter_then_o", "b", "o", "B O M", "B F3"},
    {"a_space_then_r", "Space", "r", "Space R A", "Space 4"},
    {"a_space_then_o", "Space", "o", "Space O M", "Space F3"},
    {"the_num_period_then_r", "num_period", "r", ". R A", ". 4"},
    {"the_num_period_then_o", "num_period", "o", ". O M", ". F3"},
    {"a_digit_then_r", "num_one", "r", "1 4", "1 4"},
    {"a_digit_then_o", "num_one", "o", "1 F3", "1 F3"},
    {"the_base_period_then_r", "Period", "r", ". 4", ". 4"},
    {"the_base_period_then_o", "Period", "o", ". F3", ". F3"},
    {"a_tapped_r_then_r_again", "r", "r", "R 4", "R 4"},
    {"a_tapped_r_then_o", "r", "o", "R O M", "R F3"},
};

class NumFlow : public Num, public testing::WithParamInterface<std::tuple<Flow, bool>> {};

TEST_P(NumFlow, a_hold_begun_right_after_a_key) {
    const Flow       &f       = std::get<0>(GetParam());
    const bool        hurried = std::get<1>(GetParam());
    const unsigned    gap     = hurried ? 60 : 160;  // from the last release to the hold
    const std::string before  = f.before;

    pause();
    if (before == "num_period" || before == "num_one") {
        down("r", 300);
        down(before == "num_period" ? "More" : "u", 40);
        up(before == "num_period" ? "More" : "u", 10);
        up("r", gap);
    } else {
        down(before, 40);
        up(before, gap);
    }
    down(f.thumb, 30);
    tap(std::string(f.thumb) == "r" ? "a" : "m");
    up(f.thumb, 60);

    EXPECT_EQ(chords(), hurried ? f.hurried : f.waited) << trace();
}

std::string flow_name(const testing::TestParamInfo<std::tuple<Flow, bool>> &info) {
    return std::string(std::get<0>(info.param).label) + (std::get<1>(info.param) ? "_hurried" : "_waited");
}

INSTANTIATE_TEST_SUITE_P(Each, NumFlow, testing::Combine(testing::ValuesIn(flows), testing::Bool()), flow_name);

// The same from the other side: a Sym hold begun right after a Num key. After
// the period it is a space; after a digit it is Sym.
TEST_F(Num, a_sym_hold_right_after_the_num_period_is_a_space) {
    down("r", 300);
    tap("u");
    down("More", 40);
    up("More", 10);
    up("r", 30);
    down("Space", 30);
    tap("v");
    up("Space", 60);

    EXPECT_EQ(text(), "1. v") << trace();
}

TEST_F(Num, a_sym_hold_right_after_a_digit_is_sym) {
    down("r", 300);
    tap("More");
    down("u", 40);
    up("u", 10);
    up("r", 30);
    down("Space", 30);
    tap("v");
    up("Space", 60);

    EXPECT_EQ(text(), ".1;") << trace();
}

// Num let go and taken again between two digits, 20 ms apart.
TEST_F(Num, num_taken_again_right_after_a_digit) {
    down("r", 300);
    tap("u");
    up("r", 20);
    down("r", 30);
    tap("u");
    up("r", 60);

    EXPECT_EQ(text(), "11") << trace();
}

// The base layer's slash is Shift with Period, a key of this keymap's own, so
// a number can follow it at once.
TEST_F(Num, a_number_right_after_two_base_layer_slashes) {
    pause();
    down("t", 300);
    tap("Period");
    tap("Period");
    up("t", 20);
    down("r", 30);
    tap("u");
    tap("o");
    up("r", 60);

    EXPECT_EQ(text(), "//12") << trace();
}

}  // namespace
