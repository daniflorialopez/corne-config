// Event-level tests for the Sym layer and its one trial change (SYM design
// v1, 26 December 2026): the right inner home key, Magic on the base layer,
// types a second exclamation mark while Space is held. It was a second minus.
//
// Like the other files here these drive the matrix through QMK's own
// tap-hold, combo, Caps Word and layer code with the keymap.c and config.h
// that get flashed. The first half is settled: Space is a hold for 300 ms
// before a key goes down under it. The second half is about time: which
// thumb movements are a Sym hold and which are a tapped Space, because the
// key under the new mark is Magic, and Magic after a space types "the".
//
// Tests that pin down behaviour that is NOT wanted say so.
//
// Keys carry their base-layer names: "Magic" is the right inner home key on
// whatever layer, "p" the left ring bottom key, which is the minus on Sym.

#include "events.hpp"

#include <cstring>
#include <utility>

namespace {

class Sym : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    // SYM[a b c]: one settled Space hold, the keys tapped in order under it,
    // everything released at the closing bracket.
    void sym(std::initializer_list<const char *> names) {
        down("Space", 300);
        for (const char *name : names) {
            settled(name);
        }
        up("Space", 300);
    }

    // The same thumb movement at typing speed: Space down, the key down 30 ms
    // later and up again inside the hold, Space up. 100 ms from start to end,
    // far inside the tapping term.
    void quick_sym(const std::string &name) {
        down("Space", 30);
        down(name, 40);
        up(name, 30);
        up("Space", 50);
    }

    void repeat() {
        settled("Repeat");
    }

    // Every key press since the last forget(), with the punctuation keys the
    // fixture has no short name for spelled out.
    std::string keys() const {
        std::string out = chords();
        for (const auto &swap : {std::pair<const char *, const char *>{"KC_GRV", "`"}, {"KC_EQL", "="}, {"KC_BSLS", "\\"}, {"KC_LBRC", "["}, {"KC_RBRC", "]"}, {"KC_SCLN", ";"}}) {
            for (size_t at = out.find(swap.first); at != std::string::npos; at = out.find(swap.first)) {
                out.replace(at, strlen(swap.first), swap.second);
            }
        }
        return out;
    }
};

// ---------------------------------------------------------------------------
// The nine rows of the design
// ---------------------------------------------------------------------------

// SYM[X] or SYM[Magic]: an exclamation mark, the same key event from both.
TEST_F(Sym, row1_x_and_the_magic_position_type_the_same_exclamation_mark) {
    sym({"x"});
    EXPECT_EQ(reports(), "Shift | Shift+1 | Shift | -") << trace();

    forget();
    sym({"Magic"});
    EXPECT_EQ(reports(), "Shift | Shift+1 | Shift | -") << trace();
    EXPECT_EQ(text(), "!!") << trace();
}

// SYM[Magic Magic]: two.
TEST_F(Sym, row2_twice_under_one_hold_is_two) {
    sym({"Magic", "Magic"});

    EXPECT_EQ(keys(), "Shift+1 Shift+1") << trace();
    EXPECT_EQ(text(), "!!") << trace();
}

// SYM[Magic], then Repeat: two.
TEST_F(Sym, row2_then_repeat_is_two) {
    sym({"Magic"});
    forget();
    repeat();

    EXPECT_EQ(keys(), "Shift+1") << trace();
    EXPECT_EQ(text(), "!!") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

// SYM[Magic K]: K is the equals sign of the layer.
TEST_F(Sym, row3_then_k_under_the_same_hold_is_not_equal) {
    sym({"Magic", "k"});

    EXPECT_EQ(keys(), "Shift+1 =") << trace();
    EXPECT_EQ(text(), "!=") << trace();
}

// SYM[Magic], then a fresh Magic on the base layer: the same key twice, with
// Space let go in between.
TEST_F(Sym, row3_then_a_fresh_magic_is_not_equal) {
    sym({"Magic"});
    settled("Magic");

    EXPECT_EQ(keys(), "Shift+1 =") << trace();
    EXPECT_EQ(text(), "!=") << trace();
    EXPECT_EQ(count(KC_BSPC), 0);
}

// SYM[P], then Magic: the arrow, from the minus that stays.
TEST_F(Sym, row4_p_then_magic_is_the_arrow) {
    sym({"p"});
    settled("Magic");

    EXPECT_EQ(keys(), "Minus Shift+.") << trace();
    EXPECT_EQ(text(), "->") << trace();
}

// SYM[P B]: the arrow typed out.
TEST_F(Sym, row4_p_then_b_under_the_same_hold_is_the_arrow) {
    sym({"p", "b"});

    EXPECT_EQ(keys(), "Minus Shift+.") << trace();
    EXPECT_EQ(text(), "->") << trace();
}

// SYM[P P]: two minus.
TEST_F(Sym, row5_p_twice_is_two_minus) {
    sym({"p", "p"});

    EXPECT_EQ(keys(), "Minus Minus") << trace();
    EXPECT_EQ(text(), "--") << trace();
}

// SYM[Esc], then Magic or More: q alone. The plain q takes no suffix.
TEST_F(Sym, row6_the_plain_q_then_magic_is_q_alone) {
    sym({"Esc"});
    forget();
    settled("Magic");

    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), "q") << trace();
}

TEST_F(Sym, row6_the_plain_q_then_more_is_q_alone) {
    sym({"Esc"});
    forget();
    settled("More");

    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), "q") << trace();
}

// T+K, then Magic or More: qu, que.
TEST_F(Sym, row7_the_chord_q_then_magic_is_qu) {
    chord("t", "k");
    settled("Magic");

    EXPECT_EQ(text(), "qu") << trace();
}

TEST_F(Sym, row7_the_chord_q_then_more_is_que) {
    chord("t", "k");
    settled("More");

    EXPECT_EQ(text(), "que") << trace();
}

// SYM[Apostrophe] or J+G: z.
TEST_F(Sym, row8_z_from_the_layer_and_from_the_chord) {
    sym({"Apostrophe"});
    EXPECT_EQ(text(), "z") << trace();

    chord("j", "g");
    EXPECT_EQ(text(), "zz") << trace();
}

// Tap Space, then Magic: one space, then "the".
TEST_F(Sym, row9_a_tapped_space_then_magic_is_space_the) {
    settled("Space");
    settled("Magic");

    EXPECT_EQ(keys(), "Space T H E") << trace();
    EXPECT_EQ(text(), " the") << trace();
}

// ---------------------------------------------------------------------------
// The layout: one key changed and nothing else
// ---------------------------------------------------------------------------

// Every key of the two hands under Space, row by row, left hand then right.
// The right inner top key is switched off; the right inner home key is the
// new mark.
TEST_F(Sym, the_whole_layer_row_by_row) {
    sym({"x", "w", "m", "g", "j"});
    sym({"s", "c", "n", "t", "k"});
    sym({"f", "p", "l", "d", "v"});
    EXPECT_EQ(text(), "!@#$%^&*+=~-_:;") << trace();

    sym({"Enter", "Esc", "Period", "Comma", "Apostrophe"});
    sym({"Magic", "a", "e", "i", "h"});
    sym({"More", "u", "o", "y", "b"});
    EXPECT_EQ(text(), "!@#$%^&*+=~-_:;q|\\z!({[<`)}]>") << trace();
}

TEST_F(Sym, the_top_inner_right_key_is_still_off_and_the_extra_tab_still_a_tab) {
    sym({"Enter"});
    EXPECT_EQ(reports(), "") << trace();

    sym({"Tab"});
    EXPECT_EQ(keys(), "Tab") << trace();
}

// The Num layer was not touched: its right hand under the left thumb.
TEST_F(Sym, the_num_layer_is_as_it_was) {
    down("r", 300);
    for (const char *name : {"Enter", "Esc", "Period", "Comma", "Apostrophe", "Magic", "a", "e", "i", "h", "More", "u", "o", "y", "b"}) {
        settled(name);
    }
    up("r", 300);

    EXPECT_EQ(text(), "/789-*456+.1230") << trace();
}

// On the base layer the key is Magic, as before.
TEST_F(Sym, on_the_base_layer_the_key_is_still_magic) {
    settled("t");
    settled("Magic");

    EXPECT_EQ(text(), "th") << trace();
}

// Until QWERTY v2 the QWERTY layer reached Sym from its own thumb key, which
// sits where Repeat is. That thumb holds QWERTY's Fn layer now and Sym has no
// key there: the same position is the mark of Fn's own home row.
TEST_F(Sym, qwerty_does_not_reach_sym_any_more) {
    vib_default_layer("QWERTY");
    down("Repeat", 60);
    EXPECT_FALSE(vib_layer_on("SYM")) << trace();
    settled("Magic");
    up("Repeat", 300);

    EXPECT_EQ(keys(), "Shift+6") << trace();
}

// ---------------------------------------------------------------------------
// What the mark arms, and what a hold does not
// ---------------------------------------------------------------------------

// Both marks start the same rule: X's always did.
TEST_F(Sym, the_mark_on_x_then_magic_is_not_equal_as_before) {
    sym({"x"});
    settled("Magic");

    EXPECT_EQ(text(), "!=") << trace();
}

// The rule is Magic's alone, and it is spent by one press.
TEST_F(Sym, more_and_arcane_do_nothing_after_the_mark_and_magic_only_once) {
    sym({"Magic"});
    forget();
    settled("More");
    EXPECT_EQ(reports(), "") << trace();

    sym({"Magic"});
    forget();
    settled("Arcane");
    EXPECT_EQ(reports(), "") << trace();

    sym({"Magic"});
    settled("Magic");
    settled("Magic");
    EXPECT_EQ(text(), "!!!=") << trace();
}

// Holding Space arms nothing: a hold that typed no space is no space, so
// Magic after it types no "the".
TEST_F(Sym, a_sym_hold_with_no_key_under_it_then_magic_types_nothing) {
    down("Space", 300);
    up("Space", 300);
    settled("Magic");

    EXPECT_EQ(reports(), "") << trace();
}

// Nor does it bring back the space of a moment ago: the hold closed it.
TEST_F(Sym, a_tapped_space_then_a_sym_hold_then_magic_types_nothing_more) {
    settled("Space");
    down("Space", 300);
    up("Space", 300);
    forget();
    settled("Magic");

    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), " ") << trace();
}

// Reverse Repeat has no opposite for the mark.
TEST_F(Sym, reverse_repeat_stays_silent_after_the_mark) {
    sym({"Magic"});
    forget();
    down("Repeat", 300);
    settled("More");
    up("Repeat", 300);

    EXPECT_EQ(reports(), "") << trace();
}

// Punctuation ends Caps Word, and so does the mark. As a minus this key was
// typed as an underscore inside Caps Word and the word went on; the minus on
// P still is.
TEST_F(Sym, the_mark_ends_caps_word_and_the_minus_on_p_is_still_its_underscore) {
    settled("CapsWord");
    settled("b");
    sym({"Magic"});
    settled("b");
    EXPECT_EQ(text(), "B!b") << trace();

    settled("Space");
    settled("CapsWord");
    settled("b");
    sym({"p"});
    settled("b");
    settled("Space");
    EXPECT_EQ(text(), "B!b B_B ") << trace();
}

// ---------------------------------------------------------------------------
// Release order
// ---------------------------------------------------------------------------

// Space let go while the key is still down: the mark is released as the mark
// it was pressed as, nothing sticks, and the next press of the key is Magic.
TEST_F(Sym, space_released_before_the_key_is_still_one_clean_mark) {
    down("Space", 300);
    down("Magic", 60);
    up("Space", 60);
    EXPECT_EQ(last_report(), "Shift+1") << trace();
    up("Magic", 300);

    EXPECT_EQ(reports(), "Shift | Shift+1 | Shift | -") << trace();

    settled("Magic");
    EXPECT_EQ(text(), "!=") << trace();
}

// The key pressed a second time while Space is on its way up but not up yet
// is a second mark, not Magic.
TEST_F(Sym, a_second_press_before_space_is_up_is_a_second_mark) {
    down("Space", 300);
    settled("Magic");
    down("Magic", 60);
    up("Space", 60);
    up("Magic", 300);

    EXPECT_EQ(text(), "!!") << trace();
}

// And a letter pressed before Space is up is still a Sym key: V is the
// semicolon. "!valid" needs Space up before the v.
TEST_F(Sym, a_letter_pressed_before_space_is_up_is_still_a_symbol) {
    down("Space", 300);
    settled("Magic");
    down("v", 60);
    up("Space", 60);
    up("v", 300);

    EXPECT_EQ(text(), "!;") << trace();
}

// ---------------------------------------------------------------------------
// A Sym hold or a tapped Space
// ---------------------------------------------------------------------------

// The thumb movement at typing speed, with nothing typed just before: the
// key goes down and up inside the hold, so Permissive Hold makes it Sym
// without waiting for the tapping term.
TEST_F(Sym, a_quick_hold_with_the_key_tapped_inside_it_is_the_mark) {
    quick_sym("Magic");

    EXPECT_EQ(keys(), "Shift+1") << trace();
    EXPECT_EQ(text(), "!") << trace();
}

// NOT WANTED, and not new: Space let go before the key, inside the tapping
// term, is a tapped Space -- and the key is then Magic after a space. The
// result was the same when the key was a minus on Sym, because the mistake
// never reaches Sym.
TEST_F(Sym, space_rolled_off_before_the_key_inside_the_tapping_term_is_space_the) {
    down("Space", 30);
    down("Magic", 40);
    up("Space", 30);
    up("Magic", 300);

    EXPECT_EQ(text(), " the") << trace();
}

// The same roll with the mark on X is a space and an x.
TEST_F(Sym, the_same_roll_onto_x_is_space_x) {
    down("Space", 30);
    down("x", 40);
    up("Space", 30);
    up("x", 300);

    EXPECT_EQ(text(), " x") << trace();
}

// Held past the tapping term the roll is a hold again.
TEST_F(Sym, the_same_roll_after_the_tapping_term_is_the_mark) {
    down("Space", 260);
    down("Magic", 40);
    up("Space", 30);
    up("Magic", 300);

    EXPECT_EQ(text(), "!") << trace();
}

// A fast tap of Space after a letter is a space, and Magic after it is "the".
TEST_F(Sym, a_fast_space_tap_after_a_letter_then_magic_is_space_the) {
    type({"b", "Space", "Magic"});

    EXPECT_EQ(text(), "b the") << trace();
}

// The same after an adaptive key.
TEST_F(Sym, a_fast_space_tap_after_an_adaptive_key_then_magic_is_space_the) {
    type({"t", "Magic", "Space", "Magic"});

    EXPECT_EQ(text(), "th the") << trace();
}

// Flow Tap: a tap-hold key pressed within FLOW_TAP_TERM (150 ms) of the last
// typing key is a tap at once, and Space is such a key. So the mark typed
// straight after a letter is not the mark. With X the price is " x"; here it
// is " the", because the key under the mark is Magic.
struct Gap {
    const char *name;
    unsigned    ms;  // between the letter coming up and Space going down
    bool        in_flow;
};

void PrintTo(const Gap &gap, std::ostream *os) {
    *os << gap.name;
}

class SymAfterALetter : public Sym, public testing::WithParamInterface<Gap> {};

TEST_P(SymAfterALetter, the_mark_on_the_magic_position) {
    const Gap &g = GetParam();

    down("b", 40);
    up("b", g.ms);
    quick_sym("Magic");

    EXPECT_EQ(text(), g.in_flow ? "b the" : "b!") << trace();  // the first is NOT WANTED
}

TEST_P(SymAfterALetter, the_mark_on_x) {
    const Gap &g = GetParam();

    down("b", 40);
    up("b", g.ms);
    quick_sym("x");

    EXPECT_EQ(text(), g.in_flow ? "b x" : "b!") << trace();  // the first is NOT WANTED
}

const Gap gaps[] = {
    {"after_50_ms", 50, true},
    {"after_100_ms", 100, true},
    {"after_140_ms", 140, true},
    {"after_160_ms", 160, false},
    {"after_200_ms", 200, false},
    {"after_400_ms", 400, false},
};

std::string gap_name(const testing::TestParamInfo<Gap> &info) {
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(Gap, SymAfterALetter, testing::ValuesIn(gaps), gap_name);

// After an adaptive key the same holds in the build that is flashed, where
// Magic, More and Arcane count as typing keys for Flow Tap. The comparison
// build has QMK's default there, and the hold is a hold.
TEST_F(Sym, the_mark_100_ms_after_an_adaptive_key) {
    type({"t"});
    down("Magic", 40);
    up("Magic", 100);
    quick_sym("Magic");

#ifdef HD_FLOW_TAP_AFTER_ADAPTIVE
    EXPECT_EQ(text(), "th the") << trace();  // NOT WANTED: the price of that switch
#else
    EXPECT_EQ(text(), "th!") << trace();
#endif
}

TEST_F(Sym, the_mark_160_ms_after_an_adaptive_key) {
    type({"t"});
    down("Magic", 40);
    up("Magic", 160);
    quick_sym("Magic");

    EXPECT_EQ(text(), "th!") << trace();
}

// The mark itself is not a typing key for Flow Tap, so a second hold can
// follow the first at once: two marks from two quick holds.
TEST_F(Sym, two_quick_holds_in_a_row_are_two_marks) {
    quick_sym("Magic");
    quick_sym("Magic");

    EXPECT_EQ(text(), "!!") << trace();
}

// ---------------------------------------------------------------------------
// The five words of the design
// ---------------------------------------------------------------------------

class SymWords : public Sym {
   public:
    // A capital at typing speed: Shift on the right home row (A), the letter
    // tapped inside it.
    void capital(const std::string &name) {
        down("a", 30);
        tap(name);
        up("a", 50);
    }

    // Long enough after the last letter for Space to be a hold.
    void breath() {
        idle_for(160);
    }
};

TEST_F(SymWords, no_bang) {
    capital("n");
    type({"o"});
    breath();
    quick_sym("Magic");

    EXPECT_EQ(text(), "No!") << trace();
}

// NOT WANTED: the same without the breath. See SymAfterALetter.
TEST_F(SymWords, no_bang_without_a_pause_before_space) {
    capital("n");
    type({"o"});
    quick_sym("Magic");

    EXPECT_EQ(text(), "No the") << trace();
}

TEST_F(SymWords, great_bang) {
    capital("g");
    type({"r", "e", "a", "t"});
    breath();
    quick_sym("Magic");

    EXPECT_EQ(text(), "Great!") << trace();
}

// The mark first, then a word: nothing to wait for before the hold, and the
// letters follow once Space is up.
TEST_F(SymWords, bang_valid) {
    quick_sym("Magic");
    type({"v", "a", "l", "i", "d"});

    EXPECT_EQ(text(), "!valid") << trace();
}

TEST_F(SymWords, not_equal_both_ways_inside_a_line) {
    type({"a"});
    breath();
    down("Space", 30);
    tap("Magic");
    tap("k");
    up("Space", 50);
    type({"b"});
    EXPECT_EQ(text(), "a!=b") << trace();

    type({"Space", "a"});
    breath();
    quick_sym("Magic");
    tap("Magic");
    type({"b"});
    EXPECT_EQ(text(), "a!=b a!=b") << trace();
}

TEST_F(SymWords, dash_dash_help) {
    down("Space", 30);
    tap("p");
    tap("p");
    up("Space", 50);
    type({"h", "e", "l", "p"});

    EXPECT_EQ(text(), "--help") << trace();
}

TEST_F(SymWords, dash_dash_help_with_repeat_for_the_second_dash) {
    quick_sym("p");
    tap("Repeat");
    type({"h", "e", "l", "p"});

    EXPECT_EQ(text(), "--help") << trace();
}

}  // namespace
