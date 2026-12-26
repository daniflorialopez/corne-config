// Event-level tests for Repeat after a character typed straight from the Lang
// layer (independent NAV v1 review, 24 December 2026).
//
// The Lang layer is one-shot: tap Lang, then tap the position of the
// character. That key sent its Compose sequence and told Repeat nothing, so
// the Repeat thumb replayed whatever had come before it -- a Delete, a paste,
// a cut. Repeat must copy the character instead, in the case it was typed.
//
// Like the other files here these drive the matrix through QMK's own
// tap-hold, combo, one-shot and layer code with the keymap.c and config.h
// that get flashed. Every step is a settled tap: 60 ms down, 300 ms before
// the next key, and Nav is let go completely before Lang is tapped.
//
// What is checked is the key events, not only the text: the host model shows
// a stray Delete as nothing at all.
//
// Keys carry their base-layer names. On the Lang layer "Enter" is a-acute.

#include "events.hpp"

#include <cstring>
#include <tuple>
#include <utility>

namespace {

class Lang : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    // NAV + key, with Nav already a hold when the key goes down and released
    // long before anything else happens.
    void nav(const std::string &name) {
        down("Repeat", 300);
        settled(name);
        up("Repeat", 300);
    }

    // The same with a Nav modifier held: nav_with("s", "k") is Alt+Tab by hand.
    void nav_with(const std::string &mod, const std::string &name) {
        down("Repeat", 300);
        down(mod, 60);
        settled(name);
        up(mod, 60);
        up("Repeat", 300);
    }

    // Lang, then the position of the character.
    void lang(const std::string &position) {
        settled("Lang");
        settled(position);
    }

    // The same with Shift held. Shift is a home-row hold on the base layer and
    // both Shift positions are characters on Lang, so it goes down first, and
    // it is let go again before anything else: "release Shift before Repeat".
    void shifted_lang(const std::string &position) {
        const std::string shift = position == "t" ? "a" : "t";
        down(shift, 300);
        lang(position);
        up(shift, 300);
    }

    void repeat() {
        settled("Repeat");
    }

    // Every key press since the last forget(), with ` and = spelled out.
    std::string keys() const {
        std::string out = chords();
        for (const auto &swap : {std::pair<const char *, const char *>{"KC_GRV", "`"}, {"KC_EQL", "="}}) {
            for (size_t at = out.find(swap.first); at != std::string::npos; at = out.find(swap.first)) {
                out.replace(at, strlen(swap.first), swap.second);
            }
        }
        return out;
    }
};

// ---------------------------------------------------------------------------
// The six rows of the review
// ---------------------------------------------------------------------------

struct Prior {
    const char *name;
    const char *nav_key;  // pressed as NAV + key before Lang
    const char *sends;
    const char *types;    // what that leaves in the text: a tab for Tab, else nothing
};

void PrintTo(const Prior &prior, std::ostream *os) {
    *os << prior.name;
}

class LangAfter : public Lang, public testing::WithParamInterface<Prior> {};

// NAV+H . Lang . Enter . Repeat: the command once, then a-acute twice. Not the
// command again.
TEST_P(LangAfter, a_nav_command_is_not_what_repeat_sends_after_a_lang_character) {
    const Prior &p = GetParam();

    nav(p.nav_key);
    lang("Enter");
    EXPECT_EQ(keys(), std::string(p.sends) + " Compose ' A") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' A") << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(text(), std::string(p.types) + "áá") << trace();
}

const Prior priors[] = {
    // The four rows of the review table.
    {"delete", "h", "Del", ""},
    {"paste", "g", "Shift+Ins", ""},
    {"cut", "x", "Ctrl+X", ""},
    {"undo", "w", "Ctrl+Z", ""},
    // Other things Repeat remembers.
    {"ctrl_delete", "b", "Ctrl+Del", ""},
    {"copy", "m", "Ctrl+Ins", ""},
    {"word_left", "u", "Ctrl+Left", ""},
    {"next_tab", "d", "Ctrl+Tab", ""},
    {"plain_tab", "k", "Tab", "\t"},
};

std::string prior_name(const testing::TestParamInfo<Prior> &info) {
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(Nav, LangAfter, testing::ValuesIn(priors), prior_name);

// Row 5: NAV+F, release Nav, Lang, Enter, Repeat. The switcher left Repeat
// with nothing; the character is a fresh target.
TEST_F(Lang, row5_after_the_window_switcher_repeat_copies_the_new_character) {
    nav("f");
    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | -") << trace();

    lang("Enter");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' A") << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(text(), "áá") << trace();
}

// Row 6, which already worked: the same character from the adaptive route.
TEST_F(Lang, row6_arcane_after_a_nav_command_is_repeated_as_before) {
    nav("h");
    settled("a");
    settled("Arcane");
    EXPECT_EQ(keys(), "Del A Bspc Compose ' A") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' A") << trace();
    EXPECT_EQ(text(), "áá") << trace();
}

// ---------------------------------------------------------------------------
// All 22 positions, Shift up and Shift down
// ---------------------------------------------------------------------------

struct Position {
    const char *name;
    const char *key;          // the base-layer name of the position
    const char *lower;        // what it types
    const char *upper;        // and with Shift; the same where there is no capital
    const char *lower_keys;   // the Compose sequence, as key events
    const char *upper_keys;
};

void PrintTo(const Position &position, std::ostream *os) {
    *os << position.name;
}

const Position positions[] = {
    // Left hand: three letters and four symbols.
    {"n_tilde", "m", "ñ", "Ñ", "Compose Shift+` N", "Compose Shift+` Shift+N"},
    {"c_cedilla", "g", "ç", "Ç", "Compose , C", "Compose , Shift+C"},
    {"sharp_s", "j", "ß", "ẞ", "Compose S S", "Compose Shift+S Shift+S"},
    {"inverted_question", "n", "¿", "¿", "Compose Shift+/ Shift+/", "Compose Shift+/ Shift+/"},
    {"middle_dot", "t", "·", "·", "Compose . Minus", "Compose . Minus"},
    {"euro", "k", "€", "€", "Compose C =", "Compose C ="},
    {"inverted_exclamation", "l", "¡", "¡", "Compose Shift+1 Shift+1", "Compose Shift+1 Shift+1"},
    // Right hand, top row: acute.
    {"a_acute", "Enter", "á", "Á", "Compose ' A", "Compose ' Shift+A"},
    {"e_acute", "Esc", "é", "É", "Compose ' E", "Compose ' Shift+E"},
    {"i_acute", "Period", "í", "Í", "Compose ' I", "Compose ' Shift+I"},
    {"o_acute", "Comma", "ó", "Ó", "Compose ' O", "Compose ' Shift+O"},
    {"u_acute", "Apostrophe", "ú", "Ú", "Compose ' U", "Compose ' Shift+U"},
    // Home row: grave.
    {"a_grave", "Magic", "à", "À", "Compose ` A", "Compose ` Shift+A"},
    {"e_grave", "a", "è", "È", "Compose ` E", "Compose ` Shift+E"},
    {"i_grave", "e", "ì", "Ì", "Compose ` I", "Compose ` Shift+I"},
    {"o_grave", "i", "ò", "Ò", "Compose ` O", "Compose ` Shift+O"},
    {"u_grave", "h", "ù", "Ù", "Compose ` U", "Compose ` Shift+U"},
    // Bottom row: diaeresis.
    {"a_diaeresis", "More", "ä", "Ä", "Compose Shift+' A", "Compose Shift+' Shift+A"},
    {"e_diaeresis", "u", "ë", "Ë", "Compose Shift+' E", "Compose Shift+' Shift+E"},
    {"i_diaeresis", "o", "ï", "Ï", "Compose Shift+' I", "Compose Shift+' Shift+I"},
    {"o_diaeresis", "y", "ö", "Ö", "Compose Shift+' O", "Compose Shift+' Shift+O"},
    {"u_diaeresis", "b", "ü", "Ü", "Compose Shift+' U", "Compose Shift+' Shift+U"},
};

class LangPosition : public Lang, public testing::WithParamInterface<std::tuple<Position, bool>> {};

// NAV+H, the character with Shift up or down, Shift released, Repeat. Repeat
// sends exactly that Compose sequence again, in the case that was typed, and
// nothing else: no Delete, and no Shift although none is held any more.
TEST_P(LangPosition, repeat_sends_exactly_that_character_again_in_the_case_it_was_typed) {
    const Position &p       = std::get<0>(GetParam());
    const bool      shifted = std::get<1>(GetParam());
    const char     *typed   = shifted ? p.upper : p.lower;
    const char     *sent    = shifted ? p.upper_keys : p.lower_keys;

    nav("h");
    if (shifted) {
        shifted_lang(p.key);
    } else {
        lang(p.key);
    }
    EXPECT_EQ(keys(), std::string("Del ") + sent) << trace();
    EXPECT_EQ(text(), typed) << trace();
    EXPECT_EQ(last_report(), "-") << trace();
    EXPECT_FALSE(vib_layer_on("LANG"));

    forget();
    repeat();

    EXPECT_EQ(keys(), sent) << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(text(), std::string(typed) + typed) << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

// After the character the adaptive keys have nothing to act on: a character
// from Lang is not a starter. The same vowel from the base layer would be
// replaced by Arcane; this one is not touched.
TEST_P(LangPosition, the_character_does_not_start_an_adaptive_replacement) {
    const Position &p       = std::get<0>(GetParam());
    const bool      shifted = std::get<1>(GetParam());
    const char     *typed   = shifted ? p.upper : p.lower;

    if (shifted) {
        shifted_lang(p.key);
    } else {
        lang(p.key);
    }
    forget();
    settled("Arcane");
    settled("Magic");
    settled("More");

    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), typed) << trace();
}

std::string position_name(const testing::TestParamInfo<std::tuple<Position, bool>> &info) {
    return std::string(std::get<0>(info.param).name) + (std::get<1>(info.param) ? "__shift_down" : "__shift_up");
}

INSTANTIATE_TEST_SUITE_P(All22, LangPosition, testing::Combine(testing::ValuesIn(positions), testing::Bool()), position_name);

// ---------------------------------------------------------------------------
// Both orders around a window switch, and the manual Alt+Tab
// ---------------------------------------------------------------------------

// Lang character, then NAV+F: the switcher clears it like any other target.
TEST_F(Lang, a_lang_character_before_the_switcher_is_cleared_by_it) {
    lang("Enter");
    nav("f");
    EXPECT_EQ(keys(), "Compose ' A Alt+Tab") << trace();

    forget();
    repeat();
    EXPECT_EQ(reports(), "") << trace();
    nav("More");
    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), "á") << trace();
}

TEST_F(Lang, the_same_for_a_capital_and_for_a_symbol) {
    shifted_lang("g");  // capital c-cedilla
    nav("f");
    forget();
    repeat();
    EXPECT_EQ(reports(), "") << trace();

    lang("k");  // euro
    nav("f");
    forget();
    repeat();
    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), "Ç€") << trace();
}

// A manual Alt+Tab is an ordinary command: it clears nothing, and a Lang
// character after it is what Repeat then copies.
TEST_F(Lang, after_a_manual_alt_tab_repeat_copies_the_lang_character) {
    nav_with("s", "k");
    lang("Enter");
    EXPECT_EQ(keys(), "Alt+Tab Compose ' A") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' A") << "Repeat did not copy the Lang character\n" << trace();
}

// And the other way round it is the Alt+Tab that Repeat sends, as before:
// unlike the switcher it is remembered, and it is the newer of the two.
TEST_F(Lang, a_manual_alt_tab_after_a_lang_character_is_what_repeat_sends) {
    lang("Enter");
    nav_with("s", "k");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Alt+Tab") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

// ---------------------------------------------------------------------------
// What must stay as it is
// ---------------------------------------------------------------------------

// Reverse has no opposite for a character, and does not reach back past it.
TEST_F(Lang, reverse_stays_silent_after_a_lang_character_and_repeat_still_copies_it) {
    nav("u");  // word left: reversible until something else happens
    lang("Enter");
    forget();
    nav("More");
    EXPECT_EQ(reports(), "") << trace();

    repeat();
    EXPECT_EQ(keys(), "Compose ' A") << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(count(KC_LEFT), 0);
    EXPECT_EQ(count(KC_RGHT), 0);
}

// One-shot: the layer is spent on the character. Repeat does not bring it
// back, and the key after Repeat comes off the base layer.
TEST_F(Lang, the_one_shot_layer_is_spent_on_the_character_and_repeat_does_not_bring_it_back) {
    lang("Enter");
    EXPECT_FALSE(vib_layer_on("LANG"));
    repeat();
    EXPECT_FALSE(vib_layer_on("LANG"));
    settled("Enter");
    settled("b");

    EXPECT_EQ(keys(), "Compose ' A Compose ' A Enter B") << trace();
    EXPECT_EQ(text(), "áá\nb") << trace();
}

TEST_F(Lang, repeat_twice_copies_it_twice) {
    lang("g");
    repeat();
    repeat();

    EXPECT_EQ(text(), "ççç") << trace();
}

// With nothing typed before it at all.
TEST_F(Lang, a_lang_character_is_a_target_from_a_cold_start) {
    lang("j");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose S S") << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(text(), "ßß") << trace();
}

// A later key replaces it as the target, as after any other character.
TEST_F(Lang, a_later_letter_or_command_replaces_it) {
    lang("Enter");
    settled("b");
    repeat();
    EXPECT_EQ(text(), "ább") << trace();

    lang("Enter");
    nav("h");
    forget();
    repeat();
    EXPECT_EQ(keys(), "Del") << trace();
}

// A key Repeat does not remember makes it forget the character, as it makes
// it forget a letter. Until the Repeat correction that followed SYM v1 the
// character was left standing, and Repeat reached back past the Esc to it.
// The correction and its tests are in test_repeat_forget.cpp.
TEST_F(Lang, a_key_repeat_does_not_remember_makes_it_forget_the_character) {
    lang("Enter");
    settled("Esc");
    forget();
    repeat();

    EXPECT_EQ(reports(), "") << "Repeat reached back past the Esc\n" << trace();
}

// Caps Word capitalises a Lang character and stays on, as before. Repeat
// copies the capital.
TEST_F(Lang, caps_word_capitalises_the_character_and_repeat_copies_the_capital) {
    settled("CapsWord");
    lang("Enter");
    EXPECT_EQ(keys(), "Compose ' Shift+A") << trace();

    forget();
    repeat();
    EXPECT_EQ(keys(), "Compose ' Shift+A") << "Repeat did not copy the Lang character\n" << trace();

    settled("b");
    EXPECT_EQ(text(), "ÁÁB") << trace();  // still inside the word
    settled("Space");
    settled("b");
    EXPECT_EQ(text(), "ÁÁB b") << trace();
}

// "The emitted case": the capital is repeated as a capital after Shift has
// been let go (All22), and a small letter stays small although Shift is down
// when Repeat is tapped. A held Shift is still held afterwards.
TEST_F(Lang, a_shift_held_only_while_repeat_is_tapped_does_not_change_the_case) {
    lang("Enter");
    down("t", 300);  // T held: Shift
    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' A") << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(last_report(), "Shift") << trace();  // the user's own, put back

    up("t", 300);
    EXPECT_EQ(text(), "áá") << trace();
}

TEST_F(Lang, a_shift_held_from_the_character_through_repeat_stays_held) {
    down("t", 300);
    lang("Enter");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' Shift+A") << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(last_report(), "Shift") << trace();

    up("t", 300);
    EXPECT_EQ(text(), "ÁÁ") << trace();
}

// A held Ctrl is taken off for the Compose sequence and put back, by the
// character and by its repeat alike.
TEST_F(Lang, a_held_ctrl_is_lifted_for_the_sequence_and_put_back) {
    down("c", 300);  // C held: Ctrl
    lang("Enter");
    EXPECT_EQ(reports(), "Ctrl | - | Compose | - | ' | - | A | - | Ctrl") << trace();

    forget();
    repeat();
    EXPECT_EQ(reports(), "- | Compose | - | ' | - | A | - | Ctrl") << "Repeat did not copy the Lang character\n" << trace();

    up("c", 300);
    EXPECT_EQ(text(), "áá") << trace();
}

// Arcane is as it was: it replaces the vowel, cycles on a second press, and
// Repeat copies whatever it made last.
TEST_F(Lang, arcane_still_replaces_cycles_and_is_repeated) {
    settled("a");
    settled("Arcane");
    settled("Arcane");
    repeat();
    EXPECT_EQ(text(), "àà") << trace();

    settled("c");
    settled("Arcane");
    repeat();
    EXPECT_EQ(text(), "ààçç") << trace();
}

// After a letter rather than a command: the character, not the letter.
TEST_F(Lang, after_a_letter_repeat_copies_the_lang_character_and_not_the_letter) {
    settled("b");
    lang("Enter");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' A") << "Repeat did not copy the Lang character\n" << trace();
    EXPECT_EQ(text(), "báá") << trace();
}

}  // namespace
