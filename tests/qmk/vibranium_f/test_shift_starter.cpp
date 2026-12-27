// Event-level tests for one rule of the adaptive keys: a starter is the
// CHARACTER that was typed, not the key it came from.
//
// The rules are written per character: "!" takes Magic for "!=", "?" takes
// Arcane for the inverted mark. Most symbols have a key of their own, on Sym
// or on the base layer, and there the key and the character are one. But a
// digit or a punctuation key pressed with SHIFT types another character, and
// the firmware used to file it under the key all the same:
//
//   Shift + the 1 of Num   "!"   Arcane replaced it with an inverted "!"
//   Shift + the . of Num   ">"   Arcane replaced it with a middle dot,
//                                Magic made ">/"
//   Shift + the / of Num   "?"   Magic made "?*"
//   Shift + the ; of Sym   ":"   Arcane replaced it with a middle dot
//   a minus in Caps Word   "_"   Magic made "_>"
//
// and the rules of the character itself did nothing. Found by the NUM audit
// of 27 December 2026. Now each of them behaves like the character's own key.
//
// Letters are not part of this: Shift with a letter is that letter, and its
// case travels with the starter. Neither are Period, Comma and Apostrophe on
// the base layer, which choose their character by Shift themselves.

#include "events.hpp"

#include <tuple>

namespace {

class ShiftStarter : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    void under(const std::string &thumb, const std::string &name) {
        down(thumb, 300);
        settled(name);
        up(thumb, 300);
    }

    void sym(const std::string &name) { under("Space", name); }
    void num(const std::string &name) { under("r", name); }
    void repeat() { settled("Repeat"); }
};

// ---------------------------------------------------------------------------
// Shift with a key of Num or Sym, then each adaptive key
// ---------------------------------------------------------------------------

struct Typed {
    const char *label;
    const char *thumb;   // "r" for Num, "Space" for Sym
    const char *key;     // the base-layer name of the position
    const char *shift;   // the home-row Shift of the other hand: "t" or "a"
    const char *types;   // the character Shift makes of it
    const char *magic;   // the text after Magic, More and Arcane: the character
    const char *more;    //   alone where it has no rule
    const char *arcane;
};

void PrintTo(const Typed &typed, std::ostream *os) {
    *os << typed.label;
}

const Typed typed_keys[] = {
    // Num, the whole right hand.
    {"num_slash_is_a_question_mark", "r", "Enter", "t", "?", "?", "?", "\xC2\xBF"},
    {"num_7_is_an_ampersand", "r", "Esc", "t", "&", "&", "&", "&"},
    {"num_8_is_a_star", "r", "Period", "t", "*", "*/", "*", "*"},
    {"num_9_is_a_parenthesis", "r", "Comma", "t", "(", "(", "(", "("},
    {"num_minus_is_an_underscore", "r", "Apostrophe", "t", "_", "_", "_", "_"},
    {"num_star_is_still_a_star", "r", "Magic", "t", "*", "*/", "*", "*"},
    {"num_4_is_a_dollar", "r", "a", "t", "$", "${}", "$", "$"},
    {"num_5_is_a_percent", "r", "e", "t", "%", "%", "%", "%"},
    {"num_6_is_a_caret", "r", "i", "t", "^", "^", "^", "^"},
    {"num_plus_is_still_a_plus", "r", "h", "t", "+", "+", "+", "+"},
    {"num_period_is_a_greater_than", "r", "More", "t", ">", ">=", ">", ">"},
    {"num_1_is_an_exclamation_mark", "r", "u", "t", "!", "!=", "!", "!"},
    {"num_2_is_an_at", "r", "o", "t", "@", "@", "@", "\xE2\x82\xAC"},
    {"num_3_is_a_hash", "r", "y", "t", "#", "#", "#", "#"},
    {"num_0_is_a_parenthesis", "r", "b", "t", ")", ")", ")", ")"},

    // Sym, the seven keys that are not shifted already.
    {"sym_equals_is_a_plus", "Space", "k", "a", "+", "+", "+", "+"},
    {"sym_minus_is_an_underscore", "Space", "p", "a", "_", "_", "_", "_"},
    {"sym_semicolon_is_a_colon", "Space", "v", "a", ":", ": ", ":", ":"},
    {"sym_backtick_is_a_tilde", "Space", "More", "t", "~", "~/", "~", "~"},
    {"sym_backslash_is_a_pipe", "Space", "Comma", "t", "|", "|", "|", "|"},
    {"sym_bracket_is_a_brace", "Space", "i", "t", "{", "{", "{", "{"},
    {"sym_closing_bracket_is_a_brace", "Space", "y", "t", "}", "}", "}", "}"},

    // Sym keys that carry their Shift already: holding Shift as well changes
    // nothing, before or after.
    {"sym_exclamation_mark_with_shift", "Space", "x", "a", "!", "!=", "!", "!"},
    {"sym_at_with_shift", "Space", "w", "a", "@", "@", "@", "\xE2\x82\xAC"},
    {"sym_dollar_with_shift", "Space", "g", "a", "$", "${}", "$", "$"},
    {"sym_colon_with_shift", "Space", "d", "a", ":", ": ", ":", ":"},
    {"sym_greater_than_with_shift", "Space", "b", "t", ">", ">=", ">", ">"},
};

class ShiftStarterKey : public ShiftStarter, public testing::WithParamInterface<std::tuple<Typed, const char *, bool>> {};

// Shift, the layer, the key; the layer let go; then the adaptive key, with
// the Shift let go first or still down. What follows is what the character's
// own key would get.
TEST_P(ShiftStarterKey, the_adaptive_key_acts_on_the_character_that_was_typed) {
    const Typed      &k            = std::get<0>(GetParam());
    const std::string adaptive     = std::get<1>(GetParam());
    const bool        held_through = std::get<2>(GetParam());

    down(k.shift, 300);
    under(k.thumb, k.key);
    if (!held_through) up(k.shift, 300);
    ASSERT_EQ(text(), k.types) << trace();

    forget();
    settled(adaptive);
    const std::string want = adaptive == "Magic" ? k.magic : adaptive == "More" ? k.more : k.arcane;
    EXPECT_EQ(text(), want) << trace();
    if (want == k.types) {
        EXPECT_EQ(reports(), "") << "the adaptive key sent something\n" << trace();
    }

    if (held_through) up(k.shift, 300);
    EXPECT_EQ(last_report(), "-") << trace();
}

std::string key_name(const testing::TestParamInfo<std::tuple<Typed, const char *, bool>> &info) {
    return std::string(std::get<0>(info.param).label) + "_then_" + std::get<1>(info.param) + (std::get<2>(info.param) ? "_with_shift_still_down" : "");
}

INSTANTIATE_TEST_SUITE_P(Each, ShiftStarterKey, testing::Combine(testing::ValuesIn(typed_keys), testing::Values("Magic", "More", "Arcane"), testing::Bool()), key_name);

// ---------------------------------------------------------------------------
// Caps Word
// ---------------------------------------------------------------------------

// Caps Word types a minus as an underscore, and an underscore starts nothing.
TEST_F(ShiftStarter, a_caps_word_minus_from_num_is_an_underscore_to_magic) {
    settled("CapsWord");
    settled("b");
    num("Apostrophe");
    settled("Magic");
    settled("b");
    settled("Space");

    EXPECT_EQ(text(), "B_B ") << trace();
}

TEST_F(ShiftStarter, a_caps_word_minus_from_sym_is_an_underscore_to_magic) {
    settled("CapsWord");
    settled("b");
    sym("p");
    settled("Magic");
    settled("b");
    settled("Space");

    EXPECT_EQ(text(), "B_B ") << trace();
}

// Caps Word shifts nothing else: a digit is a digit, and the period that ends
// the word is a period.
TEST_F(ShiftStarter, a_caps_word_digit_is_still_the_digit_to_arcane) {
    settled("CapsWord");
    settled("b");
    num("u");
    settled("Arcane");
    settled("Space");

    EXPECT_EQ(text(), "B\xC2\xA1 ") << trace();
}

TEST_F(ShiftStarter, a_caps_word_period_is_still_the_period_to_magic) {
    settled("CapsWord");
    settled("b");
    num("More");
    settled("Magic");

    EXPECT_EQ(text(), "B./") << trace();
}

// ---------------------------------------------------------------------------
// What had to stay as it was
// ---------------------------------------------------------------------------

// A letter with Shift is that letter: the rule is the letter's, and its case
// goes with it.
TEST_F(ShiftStarter, shift_with_a_letter_is_still_that_letter) {
    down("a", 300);
    settled("t");
    up("a", 300);
    settled("Magic");
    settled("Space");

    down("t", 300);
    settled("a");
    up("t", 300);
    settled("Magic");

    EXPECT_EQ(text(), "Th T") << trace();
}

TEST_F(ShiftStarter, shift_with_space_is_still_a_space) {
    settled("b");
    down("t", 300);
    settled("Space");
    up("t", 300);
    settled("Magic");

    EXPECT_EQ(text(), "b the") << trace();
}

// Period, Comma and Apostrophe choose their character themselves, and file it
// themselves: Shift+Period is the slash, with the Shift let go or still down.
TEST_F(ShiftStarter, the_slash_of_shift_period_is_still_a_slash) {
    down("t", 300);
    settled("Period");
    up("t", 300);
    settled("Magic");
    settled("Space");

    down("t", 300);
    settled("Period");
    settled("Magic");
    up("t", 300);

    EXPECT_EQ(text(), "/* /*") << trace();
}

TEST_F(ShiftStarter, the_question_mark_of_shift_comma_is_still_a_question_mark) {
    down("t", 300);
    settled("Comma");
    up("t", 300);
    settled("Arcane");

    EXPECT_EQ(text(), "\xC2\xBF") << trace();
}

// Without Shift nothing has changed: the period of Num is a period.
TEST_F(ShiftStarter, without_shift_the_keys_are_what_they_were) {
    num("More");
    settled("Magic");
    settled("Space");
    num("u");
    settled("Arcane");
    settled("Space");
    sym("v");
    settled("Arcane");

    EXPECT_EQ(text(), "./ \xC2\xA1 \xC2\xB7") << trace();
}

// A command is still no starter, whatever Shift makes of the key.
TEST_F(ShiftStarter, ctrl_shift_with_a_num_key_starts_nothing) {
    down("c", 300);
    down("t", 300);
    num("u");
    up("t", 300);
    up("c", 300);
    ASSERT_EQ(chords(), "Ctrl+Shift+1") << trace();

    forget();
    settled("Magic");
    settled("Arcane");
    EXPECT_EQ(reports(), "") << trace();
}

// Repeat is not involved: it sends the key with the Shift it had.
TEST_F(ShiftStarter, repeat_still_sends_the_shifted_character) {
    down("t", 300);
    num("u");
    up("t", 300);
    repeat();
    settled("Space");

    down("t", 300);
    num("More");
    up("t", 300);
    repeat();

    EXPECT_EQ(text(), "!! >>") << trace();
}

}  // namespace
