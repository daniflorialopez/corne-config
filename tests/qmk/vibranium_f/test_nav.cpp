// Event-level tests for the Nav layer (NAV design v1): the layout, Reverse
// Repeat on NAV + More, and the window switcher on NAV + F.
//
// Like test_events.cpp these drive the matrix -- this position goes down at
// this millisecond -- through QMK's own tap-hold, combo and layer code, with
// the keymap.c and config.h that get flashed. What is checked is what reaches
// the host: the key presses with their modifiers (chords()) and, where order
// matters, every single report (reports()).
//
// The notation follows the design note. nav({"u", "More"}) is NAV[U More]:
// hold the Repeat thumb, tap the physical U key, tap the physical More key,
// let go. "t+o" holds T, taps O, releases T. Keys carry their base-layer
// names whatever layer is active.
//
// Still synthetic: no host application is involved, so nothing here says what
// Ctrl+Insert does in a given terminal or whether a window switcher appears.

#include "events.hpp"

#include <sstream>

namespace {

class Nav : public Events {
   public:
    // "c+t+i": hold C, hold T, tap I, release T, release C. A bare name is a tap.
    void press(const std::string &spec) {
        std::vector<std::string> parts;
        std::stringstream        in(spec);
        for (std::string part; std::getline(in, part, '+');) {
            parts.push_back(part);
        }
        for (size_t i = 0; i + 1 < parts.size(); i++) {
            down(parts[i], 30);
        }
        tap(parts.back());
        for (size_t i = parts.size() - 1; i-- > 0;) {
            up(parts[i], 30);
        }
    }

    void hold(const std::string &layer_key, unsigned settle_ms, std::initializer_list<const char *> specs) {
        down(layer_key, settle_ms);
        for (const char *spec : specs) {
            press(spec);
        }
        up(layer_key, 60);
    }

    // NAV[...]. The thumb goes down 30 ms before the first key, so QMK has not
    // decided yet that it is a hold: the first key decides it (Permissive Hold).
    void nav(std::initializer_list<const char *> specs) {
        hold("Repeat", 30, specs);
    }

    // The same with the thumb held past the tapping term first.
    void settled_nav(std::initializer_list<const char *> specs) {
        hold("Repeat", 300, specs);
    }

    // NUM[...], on the left inner thumb.
    void num(std::initializer_list<const char *> specs) {
        hold("r", 30, specs);
    }

    void repeat() {
        tap("Repeat");
    }
};

// ---------------------------------------------------------------------------
// The layout
// ---------------------------------------------------------------------------

TEST_F(Nav, left_hand_shortcuts) {
    nav({"x", "w", "m", "g", "j", "p", "l", "d", "v", "k"});

    EXPECT_EQ(chords(), "Ctrl+X Ctrl+Z Ctrl+Ins Shift+Ins Ctrl+S Ctrl+F Ctrl+Shift+Tab Ctrl+Tab Shift+Tab Tab") << trace();
}

TEST_F(Nav, left_home_row_is_four_plain_modifiers) {
    down("Repeat", 300);
    const char *const want[][2] = {{"s", "Alt"}, {"c", "Ctrl"}, {"n", "Gui"}, {"t", "Shift"}};
    for (const auto &row : want) {
        down(row[0], 30);
        EXPECT_EQ(stream.back(), row[1]) << trace();
        up(row[0], 30);
        EXPECT_EQ(stream.back(), "-") << trace();
    }
    up("Repeat", 60);

    EXPECT_EQ(chords(), "") << trace();
}

TEST_F(Nav, right_hand_movement) {
    nav({"Enter", "Esc", "Period", "Comma", "Magic", "a", "e", "i", "u", "o"});

    EXPECT_EQ(chords(), "PgUp Home Up End PgDn Left Down Right Ctrl+Left Ctrl+Right") << trace();
}

// H and Apostrophe changed places: Backspace is above Delete now, and
// Ctrl+Delete is directly below Delete.
TEST_F(Nav, right_hand_editing) {
    type({"b", "b"});
    nav({"Apostrophe", "h", "b", "y"});

    EXPECT_EQ(chords(), "B B Bspc Del Ctrl+Del Ctrl+Bspc") << trace();
    // No look at text() here: the host model knows nothing of deleting a word.
    expect_violation("Backspace sent with a modifier held");  // the Ctrl+Backspace, on purpose
}

// Bare Insert is gone from Nav, and Reverse with nothing to reverse is silent.
TEST_F(Nav, more_alone_sends_nothing) {
    nav({"More", "More"});

    EXPECT_EQ(reports(), "") << trace();
}

TEST_F(Nav, the_extra_columns_and_the_other_thumbs_are_transparent) {
    nav({"Tab", "Bspc", "Space", "b"});

    // Tab, the user's own Backspace of it, a space, and Ctrl+Delete.
    EXPECT_EQ(chords(), "Tab Bspc Space Ctrl+Del") << trace();
}

TEST_F(Nav, shift_with_undo_is_redo) {
    settled_nav({"t+w"});

    EXPECT_EQ(chords(), "Ctrl+Shift+Z") << trace();
}

TEST_F(Nav, the_modifiers_combine_with_every_movement) {
    settled_nav({"t+u", "t+o", "c+a", "c+Esc", "c+Comma", "n+a", "n+i", "c+t+i"});

    EXPECT_EQ(chords(), "Ctrl+Shift+Left Ctrl+Shift+Right Ctrl+Left Ctrl+Home Ctrl+End Gui+Left Gui+Right Ctrl+Shift+Right") << trace();
}

// F3 stays where it was, on NUM + M.
TEST_F(Nav, f3_is_still_on_num_m) {
    num({"m"});

    EXPECT_EQ(chords(), "F3") << trace();
}

// ---------------------------------------------------------------------------
// The check rows of the design note
// ---------------------------------------------------------------------------

TEST_F(Nav, row1_word_left_repeat_reverse_reverse_repeat) {
    nav({"u"});
    repeat();
    nav({"More", "More"});
    repeat();

    EXPECT_EQ(chords(), "Ctrl+Left Ctrl+Left Ctrl+Right Ctrl+Right Ctrl+Left") << trace();
}

TEST_F(Nav, row2_a_selection_is_reversed_as_a_selection_after_shift_is_released) {
    nav({"t+o", "More"});

    EXPECT_EQ(chords(), "Ctrl+Shift+Right Ctrl+Shift+Left") << trace();
}

TEST_F(Nav, row2_the_same_built_from_held_ctrl_and_shift) {
    settled_nav({"c+t+i", "More"});

    EXPECT_EQ(chords(), "Ctrl+Shift+Right Ctrl+Shift+Left") << trace();
}

TEST_F(Nav, row3_a_fresh_movement_sets_a_new_direction) {
    nav({"u", "o", "More"});

    EXPECT_EQ(chords(), "Ctrl+Left Ctrl+Right Ctrl+Left") << trace();
}

TEST_F(Nav, row4_f3_survives_leaving_num_for_repeat_and_for_reverse) {
    num({"m"});
    repeat();
    nav({"More"});

    EXPECT_EQ(chords(), "F3 F3 Shift+F3") << trace();
}

TEST_F(Nav, row4_starting_from_shift_f3) {
    down("a", 300);  // A held: Shift
    num({"m"});
    up("a", 60);
    repeat();
    nav({"More"});

    EXPECT_EQ(chords(), "Shift+F3 Shift+F3 F3") << trace();
}

TEST_F(Nav, row5_next_tab_reversed_twice_then_repeated) {
    nav({"d", "More", "More"});
    repeat();

    EXPECT_EQ(chords(), "Ctrl+Tab Ctrl+Shift+Tab Ctrl+Shift+Tab Ctrl+Tab") << trace();
}

TEST_F(Nav, row5_the_inverse_starting_from_previous_tab) {
    nav({"l", "More", "More"});
    repeat();

    EXPECT_EQ(chords(), "Ctrl+Shift+Tab Ctrl+Tab Ctrl+Tab Ctrl+Shift+Tab") << trace();
}

// One Alt held over three steps; outside the switcher K and V are plain keys.
TEST_F(Nav, row6_one_alt_hold_over_three_steps_then_ordinary_tab_and_shift_tab) {
    nav({"f", "k", "v"});

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Alt+Tab | Alt | Shift+Alt | Shift+Alt+Tab | Shift+Alt | Alt | -") << trace();

    forget();
    nav({"k", "v"});

    EXPECT_EQ(reports(), "Tab | - | Shift | Shift+Tab | Shift | -") << trace();
}

TEST_F(Nav, row7_the_switchers_alt_is_up_before_ctrl_f) {
    nav({"f", "p"});

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | - | Ctrl | Ctrl+F | Ctrl | -") << trace();
}

// "Check a separately held Alt survives": the Alt of a held key is never
// lifted, so the host sees it down from start to finish, Ctrl+F included.
TEST_F(Nav, row7_a_separately_held_alt_survives) {
    down("Repeat", 300);
    down("s", 30);  // the Alt key of Nav
    type({"f", "p"});
    EXPECT_EQ(stream.back(), "Alt") << trace();
    up("s", 30);
    up("Repeat", 60);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Ctrl+Alt | Ctrl+Alt+F | Ctrl+Alt | Alt | -") << trace();
}

TEST_F(Nav, row7_an_alt_held_since_the_base_layer_survives_too) {
    down("h", 300);  // H held: Alt
    nav({"f", "p"});
    EXPECT_EQ(stream.back(), "Alt") << trace();
    up("h", 60);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Ctrl+Alt | Ctrl+Alt+F | Ctrl+Alt | Alt | -") << trace();
}

TEST_F(Nav, row8_delete_after_a_movement_leaves_nothing_to_reverse) {
    nav({"u", "h", "More"});

    EXPECT_EQ(chords(), "Ctrl+Left Del") << trace();
}

TEST_F(Nav, row9_repeat_after_an_adaptive_key_copies_its_last_letter) {
    type({"e", "Magic", "Repeat"});

    EXPECT_EQ(text(), "ess") << trace();
}

TEST_F(Nav, row9_entering_and_leaving_nav_cancels_a_pending_continuation) {
    type({"l", "More"});
    down("Repeat", 300);
    up("Repeat", 60);
    tap("More");

    EXPECT_EQ(text(), "lf") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// ---------------------------------------------------------------------------
// Reverse Repeat: the nine pairs, each way
// ---------------------------------------------------------------------------

struct Pair {
    const char *name;
    const char *how;       // what to press inside NAV[...]
    const char *original;  // what that sends
    const char *reverse;   // what NAV + More then sends
};

void PrintTo(const Pair &pair, std::ostream *os) {
    *os << pair.name;
}

class NavPair : public Nav, public testing::WithParamInterface<Pair> {};

// The command, its reverse, then Repeat -- which must still go the original
// way -- and the reverse once more, across leaving and re-entering Nav.
TEST_P(NavPair, reverses_and_repeat_still_goes_the_original_way) {
    const Pair &pair = GetParam();

    settled_nav({pair.how, "More"});
    repeat();
    nav({"More"});

    EXPECT_EQ(chords(), std::string(pair.original) + " " + pair.reverse + " " + pair.original + " " + pair.reverse) << trace();
}

const Pair nine_pairs[] = {
    // 1. Left / Right
    {"left", "a", "Left", "Right"},
    {"right", "i", "Right", "Left"},
    // 2. Up / Down
    {"up", "Period", "Up", "Down"},
    {"down", "e", "Down", "Up"},
    // 3. Ctrl+Left / Ctrl+Right, as the word keys and as a held Ctrl
    {"word_left", "u", "Ctrl+Left", "Ctrl+Right"},
    {"word_right", "o", "Ctrl+Right", "Ctrl+Left"},
    {"ctrl_held_left", "c+a", "Ctrl+Left", "Ctrl+Right"},
    {"ctrl_held_right", "c+i", "Ctrl+Right", "Ctrl+Left"},
    // 4. Ctrl+Up / Ctrl+Down
    {"ctrl_up", "c+Period", "Ctrl+Up", "Ctrl+Down"},
    {"ctrl_down", "c+e", "Ctrl+Down", "Ctrl+Up"},
    // 5. Home / End
    {"home", "Esc", "Home", "End"},
    {"end", "Comma", "End", "Home"},
    // 6. Ctrl+Home / Ctrl+End
    {"ctrl_home", "c+Esc", "Ctrl+Home", "Ctrl+End"},
    {"ctrl_end", "c+Comma", "Ctrl+End", "Ctrl+Home"},
    // 7. PgUp / PgDn
    {"page_up", "Enter", "PgUp", "PgDn"},
    {"page_down", "Magic", "PgDn", "PgUp"},
    // 9. Ctrl+Tab / Ctrl+Shift+Tab, as the tab keys and from held modifiers
    {"next_tab", "d", "Ctrl+Tab", "Ctrl+Shift+Tab"},
    {"previous_tab", "l", "Ctrl+Shift+Tab", "Ctrl+Tab"},
    {"ctrl_held_tab", "c+k", "Ctrl+Tab", "Ctrl+Shift+Tab"},
    {"ctrl_held_shift_tab", "c+v", "Ctrl+Shift+Tab", "Ctrl+Tab"},
    {"shift_held_next_tab", "t+d", "Ctrl+Shift+Tab", "Ctrl+Tab"},
    {"ctrl_and_shift_held_tab", "c+t+k", "Ctrl+Shift+Tab", "Ctrl+Tab"},
};

// The first seven pairs keep the Shift of the original: a selection.
const Pair shifted_pairs[] = {
    {"left", "t+a", "Shift+Left", "Shift+Right"},
    {"right", "t+i", "Shift+Right", "Shift+Left"},
    {"up", "t+Period", "Shift+Up", "Shift+Down"},
    {"down", "t+e", "Shift+Down", "Shift+Up"},
    {"word_left", "t+u", "Ctrl+Shift+Left", "Ctrl+Shift+Right"},
    {"word_right", "t+o", "Ctrl+Shift+Right", "Ctrl+Shift+Left"},
    {"ctrl_up", "c+t+Period", "Ctrl+Shift+Up", "Ctrl+Shift+Down"},
    {"ctrl_down", "c+t+e", "Ctrl+Shift+Down", "Ctrl+Shift+Up"},
    {"home", "t+Esc", "Shift+Home", "Shift+End"},
    {"end", "t+Comma", "Shift+End", "Shift+Home"},
    {"ctrl_home", "c+t+Esc", "Ctrl+Shift+Home", "Ctrl+Shift+End"},
    {"ctrl_end", "c+t+Comma", "Ctrl+Shift+End", "Ctrl+Shift+Home"},
    {"page_up", "t+Enter", "Shift+PgUp", "Shift+PgDn"},
    {"page_down", "t+Magic", "Shift+PgDn", "Shift+PgUp"},
};

std::string pair_name(const testing::TestParamInfo<Pair> &info) {
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(Nine, NavPair, testing::ValuesIn(nine_pairs), pair_name);
INSTANTIATE_TEST_SUITE_P(Selecting, NavPair, testing::ValuesIn(shifted_pairs), pair_name);

// 8. F3 / Shift+F3 lives on NUM, so it is not in the table above; row4_* has
// both directions with Repeat, and this is the plain pair.
TEST_F(Nav, pair8_f3_and_shift_f3_each_way) {
    num({"m"});
    nav({"More", "More"});

    EXPECT_EQ(chords(), "F3 Shift+F3 Shift+F3") << trace();

    forget();
    down("t", 300);  // T held: Shift
    num({"m"});
    up("t", 60);
    nav({"More", "More"});

    EXPECT_EQ(chords(), "Shift+F3 F3 F3") << trace();
}

// Press and release order of the chord Reverse builds: the modifier goes down
// first and comes up last, exactly as the key it reverses does it.
TEST_F(Nav, the_reverse_chord_is_pressed_and_released_in_order) {
    nav({"u", "More"});

    EXPECT_EQ(reports(), "Ctrl | Ctrl+Left | Ctrl | - | Ctrl | Ctrl+Right | Ctrl | -") << trace();
}

// Rolled: More goes down while U is still down. The reverse chord is still
// exactly Ctrl+Right.
//
// The last-but-one report is a wart of QMK, not of Reverse: the Ctrl inside a
// key like C(KC_LEFT) is a weak mod, and QMK clears weak mods at the next key
// press whatever that key is. So a held U is a bare Left from the moment any
// other key goes down. It is not a new key press for the host, and it matters
// only if U is then held long enough to auto-repeat.
TEST_F(Nav, reverse_rolled_over_the_key_it_reverses) {
    down("Repeat", 300);
    down("u", 30);
    down("More", 30);
    up("u", 20);
    up("More", 30);
    up("Repeat", 60);

    EXPECT_EQ(chords(), "Ctrl+Left Ctrl+Right") << trace();
    EXPECT_EQ(reports(), "Ctrl | Ctrl+Left | Ctrl+Left+Right | Ctrl+Left | Left | -") << trace();
}

// The same key both ways: D is still down when More reverses it. QMK lifts
// the Tab and presses it again, so the host gets a second, separate key press
// with Shift added.
TEST_F(Nav, reverse_rolled_over_a_tab_key_presses_tab_afresh) {
    down("Repeat", 300);
    down("d", 30);
    down("More", 30);
    up("d", 20);
    up("More", 30);
    up("Repeat", 60);

    EXPECT_EQ(chords(), "Ctrl+Tab Ctrl+Shift+Tab") << trace();
}

// ---------------------------------------------------------------------------
// Reverse Repeat: a held modifier that is no part of the chord
// ---------------------------------------------------------------------------

struct Conflict {
    const char *name;
    const char *original;  // pressed inside NAV[...]
    const char *held;      // the modifier then held while More is tapped
    const char *sent;      // what the original sends
    const char *held_as;   // what the host sees of the held modifier
    const char *reverse;   // what More sends once the modifier is released
};

void PrintTo(const Conflict &conflict, std::ostream *os) {
    *os << conflict.name;
}

class NavConflict : public Nav, public testing::WithParamInterface<Conflict> {};

// Nothing is sent, the modifier is left held, and the command is still there
// to be reversed once the modifier has been let go.
TEST_P(NavConflict, sends_nothing_and_leaves_the_modifier_held) {
    const Conflict &c = GetParam();

    down("Repeat", 300);
    press(c.original);
    EXPECT_EQ(chords(), c.sent) << trace();
    down(c.held, 30);
    EXPECT_EQ(stream.back(), c.held_as) << trace();
    forget();
    type({"More", "More"});

    EXPECT_EQ(reports(), "") << trace();  // not one report: nothing sent, nothing lifted

    up(c.held, 30);
    tap("More");
    up("Repeat", 60);

    EXPECT_EQ(chords(), c.reverse) << trace();
}

const Conflict conflicts[] = {
    {"shift_on_word_left", "u", "t", "Ctrl+Left", "Shift", "Ctrl+Right"},
    {"alt_on_word_left", "u", "s", "Ctrl+Left", "Alt", "Ctrl+Right"},
    {"gui_on_word_left", "u", "n", "Ctrl+Left", "Gui", "Ctrl+Right"},
    {"ctrl_on_plain_left", "a", "c", "Left", "Ctrl", "Right"},
    {"ctrl_on_page_up", "Enter", "c", "PgUp", "Ctrl", "PgDn"},
    {"shift_on_previous_tab", "l", "t", "Ctrl+Shift+Tab", "Shift", "Ctrl+Tab"},
    {"alt_on_next_tab", "d", "s", "Ctrl+Tab", "Alt", "Ctrl+Shift+Tab"},
};

std::string conflict_name(const testing::TestParamInfo<Conflict> &info) {
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(HeldModifier, NavConflict, testing::ValuesIn(conflicts), conflict_name);

// The Shift that made Shift+F3 is still down: its reverse is a bare F3, so
// that Shift is in the way. Nothing until it is released.
TEST_F(Nav, shift_still_held_after_shift_f3_blocks_the_bare_f3) {
    down("a", 300);  // A held: Shift
    num({"m"});
    nav({"More"});
    EXPECT_EQ(chords(), "Shift+F3") << trace();
    EXPECT_EQ(stream.back(), "Shift") << trace();

    up("a", 60);
    nav({"More"});

    EXPECT_EQ(chords(), "Shift+F3 F3") << trace();
}

// A held modifier that IS part of the chord is no conflict, and it stays held.
TEST_F(Nav, a_held_ctrl_that_belongs_to_the_chord_is_used_and_stays_held) {
    down("Repeat", 300);
    tap("u");
    down("c", 30);
    forget();
    tap("More");

    EXPECT_EQ(reports(), "Ctrl+Right | Ctrl") << trace();

    up("c", 30);
    up("Repeat", 60);
}

TEST_F(Nav, a_shift_held_through_selection_and_reverse_stays_held) {
    down("Repeat", 300);
    down("t", 30);
    tap("o");
    forget();
    tap("More");

    EXPECT_EQ(reports(), "Ctrl+Shift | Ctrl+Shift+Left | Ctrl+Shift | Shift") << trace();

    up("t", 30);
    up("Repeat", 60);
}

TEST_F(Nav, shift_held_on_plain_f3_gives_the_shift_f3_it_would_send_anyway) {
    num({"m"});
    down("Repeat", 300);
    down("t", 30);
    tap("More");
    up("t", 30);
    up("Repeat", 60);

    EXPECT_EQ(chords(), "F3 Shift+F3") << trace();
}

// ---------------------------------------------------------------------------
// Reverse Repeat: what cancels it, and what does not
// ---------------------------------------------------------------------------

struct Cancel {
    const char *name;
    const char *layer;      // "NAV", "NUM" or "BASE": where the action is pressed; "CHORD" for two base keys at once
    const char *action;     // the action in between
    const char *sent;       // what it sends
    const char *violation;  // a deliberate command Backspace, or ""
};

void PrintTo(const Cancel &cancel, std::ostream *os) {
    *os << cancel.name;
}

class NavCancel : public Nav, public testing::WithParamInterface<Cancel> {};

// NAV[U], the action, NAV[More More]: silence. No older movement takes over,
// and no alternate of the action itself is made up -- Delete has no reverse.
TEST_P(NavCancel, an_action_in_between_leaves_nothing_to_reverse) {
    const Cancel &c = GetParam();
    const std::string layer = c.layer;

    nav({"u"});
    pause();
    if (layer == "NAV") {
        settled_nav({c.action});
    } else if (layer == "NUM") {
        num({c.action});
    } else if (layer == "CHORD") {
        const std::string keys = c.action;
        chord(keys.substr(0, keys.find('+')), keys.substr(keys.find('+') + 1));
    } else {
        press(c.action);
    }
    const std::string before = chords();
    nav({"More", "More"});

    EXPECT_EQ(before, std::string("Ctrl+Left") + (c.sent[0] != '\0' ? " " : "") + c.sent) << trace();
    EXPECT_EQ(chords(), before) << trace();
    if (c.violation[0] != '\0') {
        expect_violation(c.violation);
    }
}

const Cancel cancels[] = {
    // Named in the design note.
    {"plain_tab", "NAV", "k", "Tab", ""},
    {"shift_tab", "NAV", "v", "Shift+Tab", ""},
    {"the_window_switcher", "NAV", "f", "Alt+Tab", ""},
    {"a_manual_alt_tab", "NAV", "s+k", "Alt+Tab", ""},
    {"a_super_chord", "NAV", "n+a", "Gui+Left", ""},
    {"a_letter", "BASE", "b", "B", ""},
    {"a_chord", "CHORD", "e+o", "V", ""},
    {"delete", "NAV", "h", "Del", ""},
    {"backspace", "NAV", "Apostrophe", "Bspc", "Backspace past the start of the text"},
    {"ctrl_backspace", "NAV", "y", "Ctrl+Bspc", "Backspace sent with a modifier held"},
    {"ctrl_delete", "NAV", "b", "Ctrl+Del", ""},
    {"cut", "NAV", "x", "Ctrl+X", ""},
    {"undo", "NAV", "w", "Ctrl+Z", ""},
    {"copy", "NAV", "m", "Ctrl+Ins", ""},
    {"paste", "NAV", "g", "Shift+Ins", ""},
    {"save", "NAV", "j", "Ctrl+S", ""},
    {"find", "NAV", "p", "Ctrl+F", ""},
    // A movement that is not one of the nine.
    {"alt_left", "NAV", "s+a", "Alt+Left", ""},
    {"ctrl_page_up", "NAV", "c+Enter", "Ctrl+PgUp", ""},
    {"gui_shift_right", "NAV", "n+t+i", "Shift+Gui+Right", ""},
    // Keys Repeat does not remember: Reverse must not reach back past them.
    {"another_function_key", "NUM", "t", "F9", ""},
    {"escape", "BASE", "Esc", "Esc", ""},
    {"enter", "BASE", "Enter", "Enter", ""},
    // Other base-layer presses.
    {"space", "BASE", "Space", "Space", ""},
    {"the_backspace_thumb", "BASE", "Bspc", "Bspc", "Backspace past the start of the text"},
    {"an_adaptive_key_with_nothing_to_do", "BASE", "Magic", "", ""},
    {"a_digit", "NUM", "a", "4", ""},
};

std::string cancel_name(const testing::TestParamInfo<Cancel> &info) {
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(Action, NavCancel, testing::ValuesIn(cancels), cancel_name);

// The design note's row 8 names Y, B, W and G next to H; all five are in the
// table above as ctrl_backspace, ctrl_delete, undo, paste and delete.

// "Preserve ordinary Repeat": Repeat skips F9, as it always has, and replays
// the movement before it. Reverse does not follow it there.
TEST_F(Nav, repeat_still_reaches_past_a_key_it_does_not_remember_but_reverse_does_not) {
    nav({"u"});
    pause();
    num({"t"});  // F9
    repeat();
    nav({"More"});

    EXPECT_EQ(chords(), "Ctrl+Left F9 Ctrl+Left") << trace();
}

TEST_F(Nav, a_compose_character_cannot_be_reversed) {
    nav({"u"});
    type({"c", "Arcane"});  // c-cedilla
    forget();
    nav({"More"});

    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), "ç") << trace();
}

// Modifiers and layer holds are not actions. The direction survives a Shift
// tapped on Nav, a Gui held on the base layer, a Sym hold, a Sys hold and any
// number of trips in and out of Nav.
TEST_F(Nav, modifiers_and_layer_holds_keep_the_direction) {
    nav({"u"});
    pause();

    settled_nav({"t"});  // Shift on Nav, pressed and released
    down("e", 300);      // E held: Gui
    up("e", 60);
    down("Space", 300);  // Sym
    up("Space", 60);
    down("Sys", 100);
    up("Sys", 60);
    down("Repeat", 300);  // Nav, with nothing pressed
    up("Repeat", 60);
    forget();
    nav({"More"});

    EXPECT_EQ(chords(), "Ctrl+Right") << trace();
    EXPECT_EQ(text(), "") << trace();
}

TEST_F(Nav, reverse_does_not_touch_what_repeat_remembers) {
    nav({"u", "More", "More", "More"});
    repeat();
    repeat();

    EXPECT_EQ(chords(), "Ctrl+Left Ctrl+Right Ctrl+Right Ctrl+Right Ctrl+Left Ctrl+Left") << trace();
}

// Repeat keeps the Shift of a selection as well, which is v20.4's behaviour:
// it remembers the modifiers of the press.
TEST_F(Nav, repeat_replays_a_selection_with_its_shift) {
    nav({"t+o"});
    repeat();

    EXPECT_EQ(chords(), "Ctrl+Shift+Right Ctrl+Shift+Right") << trace();
}

// ---------------------------------------------------------------------------
// The window switcher
// ---------------------------------------------------------------------------

TEST_F(Nav, f_then_letting_go_of_nav_is_a_single_switch) {
    nav({"f"});

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | -") << trace();
}

TEST_F(Nav, f_again_steps_forward) {
    nav({"f", "f", "f"});

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Alt+Tab | Alt | Alt+Tab | Alt | -") << trace();
}

TEST_F(Nav, the_tab_of_the_extra_column_steps_as_k_does) {
    nav({"f", "Tab"});

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Alt+Tab | Alt | -") << trace();
}

// No timeout: the Alt is still down after a minute, and K still steps.
TEST_F(Nav, the_switcher_has_no_timeout) {
    down("Repeat", 30);
    tap("f");
    idle_for(60000);
    EXPECT_EQ(stream.back(), "Alt") << trace();
    tap("k");
    up("Repeat", 60);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Alt+Tab | Alt | -") << trace();
}

TEST_F(Nav, a_movement_ends_the_switcher_first) {
    nav({"f", "a"});

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | - | Left | -") << trace();
}

// Once something else has ended it, K and V are plain keys again although Nav
// is still held, and F starts a fresh switcher.
TEST_F(Nav, after_the_switcher_ended_k_and_v_are_plain_and_f_starts_again) {
    nav({"f", "a", "k", "v", "f"});

    EXPECT_EQ(chords(), "Alt+Tab Left Tab Shift+Tab Alt+Tab") << trace();
    EXPECT_EQ(stream.back(), "-") << trace();
}

// A modifier counts as something else: Ctrl then K is Ctrl+Tab, never
// Ctrl+Alt+Tab.
TEST_F(Nav, a_modifier_pressed_during_the_switcher_ends_it) {
    down("Repeat", 30);
    tap("f");
    down("c", 30);
    tap("k");
    up("c", 30);
    up("Repeat", 60);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | - | Ctrl | Ctrl+Tab | Ctrl | -") << trace();
}

// A tap-hold key ends it at the moment it goes down, not 250 ms later when
// QMK decides what it was.
TEST_F(Nav, a_tap_hold_thumb_ends_the_switcher_when_it_goes_down) {
    down("Repeat", 30);
    tap("f");
    down("Space", 10);
    EXPECT_EQ(stream.back(), "-") << trace();  // Alt is up; Space itself is still undecided
    up("Space", 60);
    up("Repeat", 60);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | - | Space | -") << trace();
}

// A step key that is still down when Nav is let go: its Tab comes up with the
// Alt, not after it, so it cannot go on repeating as a bare Tab.
TEST_F(Nav, a_step_still_held_when_nav_is_released_is_released_with_the_alt) {
    down("Repeat", 30);
    tap("f");
    down("k", 30);
    up("Repeat", 60);
    up("k", 60);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Alt+Tab | Alt | -") << trace();
}

// The Alt of a held key and the switcher's Alt are kept apart. Releasing the
// held one in the middle changes nothing for the host: "keep Alt down while
// NAV stays held".
TEST_F(Nav, releasing_a_held_alt_mid_switch_does_not_lift_the_switchers_alt) {
    down("Repeat", 300);
    down("s", 30);
    tap("f");
    up("s", 30);
    EXPECT_EQ(stream.back(), "Alt") << trace();
    tap("k");
    up("Repeat", 60);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Alt+Tab | Alt | -") << trace();
}

// Held modifiers are the user's: a Shift held before F goes out with it.
TEST_F(Nav, a_shift_held_before_f_is_passed_through) {
    down("Repeat", 300);
    down("t", 30);
    tap("f");
    up("t", 30);
    up("Repeat", 60);

    EXPECT_EQ(reports(), "Shift | Shift+Alt | Shift+Alt+Tab | Shift+Alt | Alt | -") << trace();
}

// Out of Repeat's history: Repeat after a switch replays the command from
// before it, and the switch has left nothing to reverse.
TEST_F(Nav, the_switcher_stays_out_of_repeats_history_and_closes_reverse) {
    nav({"u", "f", "k", "v"});
    forget();
    repeat();
    nav({"More"});

    EXPECT_EQ(chords(), "Ctrl+Left") << trace();
}

TEST_F(Nav, switcher_steps_are_not_remembered_as_tab) {
    nav({"f", "k"});
    forget();
    repeat();

    EXPECT_EQ(reports(), "") << trace();
}

TEST_F(Nav, outside_the_switcher_tab_is_remembered_as_before) {
    nav({"k"});
    repeat();

    EXPECT_EQ(chords(), "Tab Tab") << trace();
}

// ---------------------------------------------------------------------------
// The adaptive keys are cancelled by Nav
// ---------------------------------------------------------------------------

TEST_F(Nav, a_movement_cancels_a_pending_continuation) {
    type({"l", "More"});
    nav({"a", "i"});
    tap("More");

    EXPECT_EQ(text(), "lf") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

TEST_F(Nav, an_edit_on_nav_cancels_a_pending_replacement) {
    type({"b", "v"});
    nav({"h"});  // Delete
    tap("Magic");

    EXPECT_EQ(text(), "bv") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

TEST_F(Nav, entering_nav_ends_an_accent_cycle) {
    type({"a", "Arcane"});
    down("Repeat", 300);
    up("Repeat", 60);
    tap("Arcane");

    EXPECT_EQ(text(), "á") << trace();
    EXPECT_EQ(count(KC_BSPC), 1);  // the one that made the accent
}

TEST_F(Nav, reverse_repeat_cancels_a_pending_continuation) {
    type({"k", "Magic"});  // q, waiting for u
    nav({"More"});
    tap("Magic");

    EXPECT_EQ(text(), "q") << trace();
}

TEST_F(Nav, repeat_cancels_a_pending_continuation_and_copies_the_last_letter) {
    type({"l", "More", "Repeat", "More"});

    EXPECT_EQ(text(), "lff") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

TEST_F(Nav, the_window_switcher_cancels_a_pending_continuation) {
    type({"n", "Magic"});  // ng, waiting for n't
    nav({"f"});
    tap("Magic");

    EXPECT_EQ(text(), "ng") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// ---------------------------------------------------------------------------
// The QWERTY routes into Nav
// ---------------------------------------------------------------------------
// On QWERTY the Nav keys are the top key of the right extra column ("Tab" on
// the base layer) and the left inner thumb ("r"); the right inner thumb
// ("Repeat") is Sym. Keys keep their base-layer names here too.

class NavQwerty : public Nav {
   public:
    NavQwerty() {
        vib_default_layer("QWERTY");
    }
    ~NavQwerty() {
        vib_default_layer("BASE");
    }
};

TEST_F(NavQwerty, both_nav_keys_open_nav) {
    hold("Tab", 30, {"a"});
    hold("r", 30, {"i"});

    EXPECT_EQ(chords(), "Left Right") << trace();
}

// The compatibility assumption of the design note: the right inner thumb of
// Nav is still Alt Repeat here, and does not fall through to Sym.
TEST_F(NavQwerty, the_right_inner_thumb_is_still_alt_repeat_and_not_sym) {
    down("Tab", 30);
    tap("a");
    down("Repeat", 20);
    EXPECT_FALSE(vib_layer_on("SYM"));
    up("Repeat", 30);
    up("Tab", 60);

    EXPECT_EQ(chords(), "Left Right") << trace();
}

// Unlike Reverse, it has QMK's generic alternates: Delete gives Backspace.
TEST_F(NavQwerty, alt_repeat_keeps_its_generic_alternates) {
    hold("Tab", 30, {"h", "Repeat"});

    EXPECT_EQ(chords(), "Del Bspc") << trace();
    expect_violation("Backspace past the start of the text");
}

TEST_F(NavQwerty, reverse_repeat_is_on_the_more_position) {
    hold("Tab", 30, {"u", "More", "More"});
    hold("r", 30, {"More"});

    EXPECT_EQ(chords(), "Ctrl+Left Ctrl+Right Ctrl+Right Ctrl+Right") << trace();
}

// The two reverse keys do not feed each other: what Alt Repeat sends is not a
// command Reverse will reverse.
TEST_F(NavQwerty, what_alt_repeat_sends_is_not_reversed) {
    hold("Tab", 30, {"a", "Repeat", "More"});

    EXPECT_EQ(chords(), "Left Right") << trace();
}

TEST_F(NavQwerty, the_switcher_ends_when_the_nav_key_is_released) {
    hold("r", 30, {"f", "k"});

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | Alt+Tab | Alt | -") << trace();
}

// Out of QMK's history as well: after a switch Alt Repeat has no older
// movement to alternate, and pressing it ends the switcher like any other key.
TEST_F(NavQwerty, the_switcher_leaves_alt_repeat_nothing_to_alternate) {
    hold("Tab", 30, {"a", "f", "k", "Repeat", "Repeat"});

    EXPECT_EQ(reports(), "Left | - | Alt | Alt+Tab | Alt | Alt+Tab | Alt | -") << trace();
}

// ---------------------------------------------------------------------------
// What had to stay as it was
// ---------------------------------------------------------------------------

// O/Num with a left-hand key, which is what it is for; and F3 comes out of it
// to Repeat and Reverse the same as out of R/Num.
TEST_F(Nav, o_still_opens_num_and_f3_survives_leaving_it) {
    hold("o", 30, {"m"});
    repeat();
    nav({"More"});

    EXPECT_EQ(chords(), "F3 F3 Shift+F3") << trace();
    EXPECT_EQ(text(), "") << trace();
}

// Held past the tapping term it reaches the digits of its own hand as well.
TEST_F(Nav, o_held_past_the_tapping_term_reaches_the_digits) {
    hold("o", 300, {"a", "e"});

    EXPECT_EQ(text(), "45") << trace();
}

TEST_F(Nav, lang_is_still_a_one_shot_layer) {
    type({"Lang", "Enter", "e"});  // a-acute sits on the Enter position

    EXPECT_EQ(text(), "áe") << trace();
}

TEST_F(Nav, sys_and_the_mouse_toggle_still_work) {
    down("Sys", 30);
    EXPECT_TRUE(vib_layer_on("SYS"));
    tap("j");  // Mouse toggle
    up("Sys", 30);
    EXPECT_FALSE(vib_layer_on("SYS"));
    EXPECT_TRUE(vib_layer_on("MOUSE"));

    tap("j");  // the same position leaves it
    EXPECT_FALSE(vib_layer_on("MOUSE"));
    EXPECT_EQ(reports(), "") << trace();
}

TEST_F(Nav, a_tap_of_the_nav_thumb_is_still_repeat) {
    type({"b", "Repeat", "Repeat"});

    EXPECT_EQ(text(), "bbb") << trace();
    EXPECT_FALSE(vib_layer_on("NAV"));
}

// The two keys Nav handles itself end Caps Word, as the Alt+Tab and Insert
// they replaced did, and as every movement does.
TEST_F(Nav, the_window_switcher_ends_caps_word) {
    type({"CapsWord", "b"});
    nav({"f"});
    tap("b");

    EXPECT_EQ(text(), "Bb") << trace();
}

TEST_F(Nav, reverse_repeat_ends_caps_word) {
    type({"CapsWord", "b"});
    nav({"More"});
    tap("b");

    EXPECT_EQ(text(), "Bb") << trace();
}

TEST_F(Nav, a_movement_ends_caps_word_as_before) {
    type({"CapsWord", "b"});
    nav({"e"});
    tap("b");

    EXPECT_EQ(text(), "Bb") << trace();
}

// NOT WANTED, older than this layout, and a property of chords rather than of
// Nav: T and K pressed together straight after the thumb, before QMK has
// decided the thumb is a hold, are still the base layer's T and K to the chord
// code, and T+K is q. Shift and Tab on Nav sit on exactly those two keys.
// Anything that resolves the hold first -- one key tapped, or 250 ms -- makes
// them Shift and Tab. V gives Shift+Tab without the chord.
TEST_F(Nav, t_and_k_together_before_the_hold_is_decided_are_still_the_q_chord) {
    down("Repeat", 30);
    down("t", 10);
    down("k", 30);
    up("k", 20);
    up("t", 30);
    up("Repeat", 60);

    EXPECT_EQ(chords(), "Q") << trace();
}

TEST_F(Nav, t_and_k_together_once_the_hold_is_decided_are_shift_tab) {
    down("Repeat", 300);
    down("t", 10);
    down("k", 30);
    up("k", 20);
    up("t", 30);
    up("Repeat", 60);

    EXPECT_EQ(chords(), "Shift+Tab") << trace();
}

// A property of tap-hold, not of Nav, pinned here because it decides what a
// hurried NAV + key does: when the thumb comes up BEFORE the key it was meant
// to modify, inside the tapping term, QMK reads the thumb as a tap. That is
// Repeat, and then the base-layer key.
TEST_F(Nav, a_thumb_released_before_the_key_is_a_repeat_tap_and_a_letter) {
    tap("b");
    pause();
    down("Repeat", 30);
    down("u", 30);
    up("Repeat", 20);
    up("u", 60);

    EXPECT_EQ(text(), "bbu") << trace();
    EXPECT_EQ(count(KC_LEFT), 0);
}

// Layer order, pinned: _NUM lies above _NAV. With NUM still held, the More
// position is the period of the number pad, not Reverse. The design note's
// check releases NUM first.
TEST_F(Nav, with_num_still_held_the_more_position_is_the_num_layers_period) {
    down("r", 30);
    tap("m");  // F3
    down("Repeat", 300);
    tap("More");
    up("Repeat", 30);
    up("r", 60);

    EXPECT_EQ(chords(), "F3 .") << trace();
    EXPECT_EQ(text(), ".") << trace();
}

}  // namespace
