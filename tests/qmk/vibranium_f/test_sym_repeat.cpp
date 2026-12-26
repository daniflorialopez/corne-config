// Event-level tests for Repeat after a symbol (SYM design v1, 26 December
// 2026, "Independent Repeat checks").
//
// Three things Repeat got wrong, all older than the Sym review:
//
//   - six symbols of the Sym layer, and the plus of the Num layer, were not in
//     Repeat's memory at all, so the Repeat thumb replayed whatever had come
//     before them: a letter, an accented character, a Delete, a paste;
//   - Shift+Period types a slash, and Repeat sent that slash with the Shift
//     that had only chosen it: "/?";
//   - a minus typed inside Caps Word comes out as an underscore, and Repeat
//     sent a minus.
//
// Like the other files here these drive the matrix through QMK's own
// tap-hold, combo, Caps Word and layer code with the keymap.c and config.h
// that get flashed. Every step is settled: 60 ms down, 300 ms before the next
// key, and a layer thumb is a hold for 300 ms before its key goes down.
//
// What is checked is the key events, not only the text: the host model shows
// a stray Delete as nothing at all.
//
// Nothing here depends on which symbol sits where. The sweep at the end reads
// what each position sends and asks Repeat for the same; the named symbols
// are the seven the design lists, on the positions they have had throughout.
//
// Keys carry their base-layer names. On the Sym layer "j" is the percent sign.

#include "events.hpp"

#include <cstring>
#include <tuple>
#include <utility>

namespace {

class SymRepeat : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    // One key under a layer thumb that is already a hold when the key goes
    // down, and released long before anything else happens.
    void under(const std::string &thumb, const std::string &name) {
        down(thumb, 300);
        settled(name);
        up(thumb, 300);
    }

    void nav(const std::string &name) {
        under("Repeat", name);
    }

    void sym(const std::string &name) {
        under("Space", name);
    }

    // The left thumb's Num, so that the right hand is free for the numpad.
    void num(const std::string &name) {
        under("r", name);
    }

    void lang(const std::string &position) {
        settled("Lang");
        settled(position);
    }

    void repeat() {
        settled("Repeat");
    }

    // NAV + More.
    void reverse() {
        nav("More");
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
// The seven symbols, after text, after a Compose character, after an edit
// ---------------------------------------------------------------------------

struct Symbol {
    const char *name;
    const char *layer;  // "SYM" or "NUM"
    const char *key;    // the base-layer name of the position
    const char *sends;
    const char *types;
};

void PrintTo(const Symbol &symbol, std::ostream *os) {
    *os << symbol.name;
}

const Symbol symbols[] = {
    {"percent", "SYM", "j", "Shift+5", "%"},
    {"caret", "SYM", "s", "Shift+6", "^"},
    {"ampersand", "SYM", "c", "Shift+7", "&"},
    {"plus", "SYM", "t", "Shift+=", "+"},
    {"underscore", "SYM", "l", "Shift+Minus", "_"},
    {"pipe", "SYM", "Period", "Shift+\\", "|"},
    {"num_plus", "NUM", "h", "Shift+=", "+"},
};

struct Before {
    const char *name;
    const char *sends;
    const char *types;
};

void PrintTo(const Before &before, std::ostream *os) {
    *os << before.name;
}

const Before befores[] = {
    {"a_letter", "B", "b"},
    {"an_arcane_character", "A Bspc Compose ' A", "á"},
    {"a_lang_character", "Compose ' A", "á"},
    {"delete", "Del", ""},
    {"cut", "Ctrl+X", ""},
    {"paste", "Shift+Ins", ""},
    {"undo", "Ctrl+Z", ""},
};

class SymbolAfter : public SymRepeat, public testing::WithParamInterface<std::tuple<Symbol, Before>> {
   public:
    void before(const std::string &name) {
        if (name == "a_letter") {
            settled("b");
        } else if (name == "an_arcane_character") {
            settled("a");
            settled("Arcane");
        } else if (name == "a_lang_character") {
            lang("Enter");
        } else if (name == "delete") {
            nav("h");
        } else if (name == "cut") {
            nav("x");
        } else if (name == "paste") {
            nav("g");
        } else if (name == "undo") {
            nav("w");
        } else {
            ADD_FAILURE() << "no such step: " << name;
        }
    }

    void symbol(const Symbol &s) {
        under(std::string(s.layer) == "NUM" ? "r" : "Space", s.key);
    }
};

// Something, then the symbol, then Repeat: the symbol again and nothing else.
// Then NAV+More: nothing, there is no opposite of a character.
TEST_P(SymbolAfter, repeat_sends_the_symbol_and_reverse_stays_silent) {
    const Symbol &s = std::get<0>(GetParam());
    const Before &b = std::get<1>(GetParam());

    before(b.name);
    symbol(s);
    EXPECT_EQ(keys(), std::string(b.sends) + " " + s.sends) << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), s.sends) << "Repeat did not send the symbol\n" << trace();
    EXPECT_EQ(text(), std::string(b.types) + s.types + s.types) << trace();
    EXPECT_EQ(last_report(), "-") << trace();

    forget();
    reverse();

    EXPECT_EQ(reports(), "") << "Reverse Repeat sent something\n" << trace();
}

std::string symbol_after_name(const testing::TestParamInfo<std::tuple<Symbol, Before>> &info) {
    return std::string(std::get<0>(info.param).name) + "__after_" + std::get<1>(info.param).name;
}

INSTANTIATE_TEST_SUITE_P(Seven, SymbolAfter, testing::Combine(testing::ValuesIn(symbols), testing::ValuesIn(befores)), symbol_after_name);

class SymbolAlone : public SymbolAfter {};

// A movement that Reverse could turn round, then the symbol: Reverse does not
// reach back past it, and Repeat copies the symbol, not the movement.
TEST_P(SymbolAlone, reverse_does_not_reach_back_past_the_symbol_to_a_movement) {
    const Symbol &s = std::get<0>(GetParam());

    nav("u");  // word left
    symbol(s);
    forget();
    reverse();
    EXPECT_EQ(reports(), "") << "Reverse Repeat sent something\n" << trace();

    repeat();
    EXPECT_EQ(keys(), s.sends) << "Repeat did not send the symbol\n" << trace();
    EXPECT_EQ(count(KC_LEFT), 0);
    EXPECT_EQ(count(KC_RGHT), 0);
}

// The symbol is no starter: none of the three adaptive keys has anything to
// act on. Each gets a fresh symbol, because an adaptive press that finds no
// rule still spends the context and would hide a rule on the next key.
TEST_P(SymbolAlone, the_symbol_does_not_start_an_adaptive_replacement) {
    const Symbol &s = std::get<0>(GetParam());

    for (const char *adaptive : {"Magic", "More", "Arcane"}) {
        symbol(s);
        forget();
        settled(adaptive);
        EXPECT_EQ(reports(), "") << adaptive << " acted on the symbol\n" << trace();
    }
    EXPECT_EQ(text(), std::string(s.types) + s.types + s.types) << trace();
}

TEST_P(SymbolAlone, repeat_twice_sends_it_twice_and_a_later_key_replaces_it) {
    const Symbol &s = std::get<0>(GetParam());

    symbol(s);
    repeat();
    repeat();
    EXPECT_EQ(text(), std::string(s.types) + s.types + s.types) << trace();

    nav("h");
    forget();
    repeat();
    EXPECT_EQ(keys(), "Del") << trace();
}

std::string symbol_alone_name(const testing::TestParamInfo<std::tuple<Symbol, Before>> &info) {
    return std::get<0>(info.param).name;
}

INSTANTIATE_TEST_SUITE_P(Seven, SymbolAlone, testing::Combine(testing::ValuesIn(symbols), testing::Values(befores[0])), symbol_alone_name);

// ---------------------------------------------------------------------------
// Around the symbol: the Lang correction, the window switcher, a shortcut
// ---------------------------------------------------------------------------

// The Lang correction of 24 December is untouched: a Lang character typed
// after a symbol is what Repeat copies, and the other way round the symbol.
TEST_F(SymRepeat, a_lang_character_after_a_symbol_is_what_repeat_copies) {
    sym("j");
    lang("Enter");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Compose ' A") << trace();
    EXPECT_EQ(text(), "%áá") << trace();
}

TEST_F(SymRepeat, a_symbol_after_a_lang_character_is_what_repeat_sends) {
    lang("Enter");
    sym("j");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Shift+5") << "Repeat did not send the symbol\n" << trace();
    EXPECT_EQ(text(), "á%%") << trace();
}

// The window switcher forgets a symbol like any other target, and a symbol
// typed in the new window is a fresh one.
TEST_F(SymRepeat, the_window_switcher_forgets_a_symbol_and_a_new_one_is_a_fresh_target) {
    sym("c");
    nav("f");
    forget();
    repeat();
    EXPECT_EQ(reports(), "") << trace();

    sym("s");
    forget();
    repeat();
    EXPECT_EQ(keys(), "Shift+6") << "Repeat did not send the symbol\n" << trace();
}

// "Preserve intentional shortcut modifiers." Ctrl with the plus is zoom in:
// Repeat zooms in again after Ctrl has been let go, as it does for any other
// key pressed with Ctrl. Ctrl is held from the base layer, because on Sym the
// home row is symbols.
TEST_F(SymRepeat, a_shortcut_on_a_symbol_is_repeated_with_its_modifier) {
    down("i", 300);  // I held: Ctrl
    sym("t");        // plus
    up("i", 300);
    EXPECT_EQ(keys(), "Ctrl+Shift+=") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "Ctrl+Shift+=") << "Repeat did not send the shortcut\n" << trace();
    EXPECT_EQ(last_report(), "-") << trace();
    EXPECT_EQ(text(), "") << trace();
}

// The same with a symbol Repeat has always remembered, for comparison.
TEST_F(SymRepeat, a_shortcut_on_minus_is_repeated_with_its_modifier_as_before) {
    down("i", 300);
    sym("p");  // minus
    up("i", 300);
    forget();
    repeat();

    EXPECT_EQ(keys(), "Ctrl+Minus") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

// Shift held from the base layer with a Sym key is that key's shifted form,
// remembered with the Shift: semicolon becomes colon, and Repeat sends colon.
TEST_F(SymRepeat, shift_with_the_semicolon_is_a_colon_and_repeat_sends_a_colon) {
    down("t", 300);  // T held: Shift
    sym("v");        // semicolon
    up("t", 300);
    EXPECT_EQ(keys(), "Shift+;") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "Shift+;") << trace();
    EXPECT_EQ(text(), "::") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

// ---------------------------------------------------------------------------
// Shift+Period, Shift+Comma, Shift+Apostrophe
// ---------------------------------------------------------------------------
// The three punctuation keys choose their character by Shift and send it with
// the Shift taken off. Repeat has to send that character, not the character
// with the Shift put back on.

class SymRepeatPunctuation : public SymRepeat {
   public:
    // Shift is T, a home-row hold on the other hand, and it is let go again
    // before Repeat: "Shift+Period, release Shift, Repeat".
    void shifted(const std::string &name) {
        down("t", 300);
        settled(name);
        up("t", 300);
    }
};

TEST_F(SymRepeatPunctuation, shift_period_then_repeat_is_two_slashes) {
    shifted("Period");
    EXPECT_EQ(keys(), "/") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "/") << "Repeat did not send the slash as it was typed\n" << trace();
    EXPECT_EQ(text(), "//") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

TEST_F(SymRepeatPunctuation, the_same_after_an_edit_and_repeated_twice) {
    nav("h");
    shifted("Period");
    forget();
    repeat();
    repeat();

    EXPECT_EQ(keys(), "/ /") << "Repeat did not send the slash as it was typed\n" << trace();
    EXPECT_EQ(text(), "///") << trace();
}

TEST_F(SymRepeatPunctuation, shift_comma_then_repeat_is_two_question_marks) {
    shifted("Comma");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Shift+/") << trace();
    EXPECT_EQ(text(), "??") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

TEST_F(SymRepeatPunctuation, shift_apostrophe_then_repeat_is_two_double_quotes) {
    shifted("Apostrophe");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Shift+'") << trace();
    EXPECT_EQ(text(), "\"\"") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

TEST_F(SymRepeatPunctuation, the_three_keys_without_shift_are_repeated_as_they_are) {
    settled("Period");
    repeat();
    settled("Comma");
    repeat();
    settled("Apostrophe");
    repeat();

    EXPECT_EQ(keys(), ". . , , ' '") << trace();
    EXPECT_EQ(text(), "..,,''") << trace();
}

// A shortcut is still a shortcut. Ctrl+Period is repeated as Ctrl+Period; and
// Ctrl+Shift+Period, which the key sends as Ctrl+Slash, as Ctrl+Slash.
TEST_F(SymRepeatPunctuation, ctrl_period_is_repeated_with_its_ctrl) {
    down("c", 300);  // C held: Ctrl
    settled("Period");
    up("c", 300);
    EXPECT_EQ(keys(), "Ctrl+.") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "Ctrl+.") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

TEST_F(SymRepeatPunctuation, ctrl_shift_period_is_repeated_as_the_ctrl_slash_it_sent) {
    down("c", 300);  // Ctrl
    down("t", 300);  // and Shift
    settled("Period");
    up("t", 300);
    up("c", 300);
    EXPECT_EQ(keys(), "Ctrl+/") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), "Ctrl+/") << "Repeat did not send the shortcut as it was sent\n" << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

// With Shift STILL HELD when Repeat is tapped it is the slash as well. This
// test pinned "/?" when the file was written: Repeat added the held Shift to
// what it sent, as it does for every other key ("a", Shift+Repeat is "aA").
// The correction and the rest of its tests are in test_repeat_forget.cpp.
TEST_F(SymRepeatPunctuation, with_shift_still_held_at_repeat_it_is_the_slash_again) {
    down("t", 300);
    settled("Period");
    forget();
    repeat();

    EXPECT_EQ(keys(), "/") << trace();
    EXPECT_EQ(last_report(), "Shift") << trace();

    up("t", 300);
    EXPECT_EQ(text(), "//") << trace();
}

// ---------------------------------------------------------------------------
// Caps Word
// ---------------------------------------------------------------------------

// Inside Caps Word the minus is an underscore (QMK's own rule, for
// CONSTANT_NAMES) and the word goes on. Repeat sends another underscore.
TEST_F(SymRepeat, caps_word_then_minus_is_an_underscore_and_repeat_sends_an_underscore) {
    settled("CapsWord");
    settled("b");
    sym("p");  // minus
    EXPECT_EQ(keys(), "Shift+B Shift+Minus") << trace();

    forget();
    repeat();
    EXPECT_EQ(keys(), "Shift+Minus") << "Repeat did not send the underscore that was typed\n" << trace();

    settled("b");
    EXPECT_EQ(text(), "B__B") << trace();  // still inside the word
    settled("Space");
    settled("b");
    EXPECT_EQ(text(), "B__B b") << trace();
}

// Outside Caps Word a minus is a minus.
TEST_F(SymRepeat, without_caps_word_minus_is_repeated_as_minus) {
    settled("b");
    sym("p");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Minus") << trace();
    EXPECT_EQ(text(), "b--") << trace();
}

// Once Caps Word is over, a minus typed inside it is a minus again: Repeat
// presses the key as it is now, the way it treats a letter.
TEST_F(SymRepeat, a_minus_from_inside_caps_word_is_a_minus_once_caps_word_is_off) {
    settled("CapsWord");
    settled("b");
    sym("p");
    settled("CapsWord");  // off again
    forget();
    repeat();

    EXPECT_EQ(keys(), "Minus") << trace();
    EXPECT_EQ(text(), "B_-") << trace();
}

// The underscore key itself continues Caps Word too, and is one of the six.
TEST_F(SymRepeat, caps_word_then_the_underscore_key_and_repeat) {
    settled("CapsWord");
    settled("b");
    sym("l");  // underscore
    forget();
    repeat();
    EXPECT_EQ(keys(), "Shift+Minus") << "Repeat did not send the symbol\n" << trace();

    settled("b");
    EXPECT_EQ(text(), "B__B") << trace();
    settled("Space");  // ends the word, and takes Caps Word's Shift with it
}

// Only the minus: a digit inside Caps Word is a digit, and so is its Repeat.
TEST_F(SymRepeat, caps_word_then_a_digit_and_repeat_is_the_digit) {
    settled("CapsWord");
    settled("b");
    num("u");  // 1
    forget();
    repeat();
    EXPECT_EQ(keys(), "1") << trace();

    settled("b");
    EXPECT_EQ(text(), "B11B") << trace();
    settled("Space");
}

// A minus that was a shortcut is not rewritten by a Caps Word switched on
// afterwards: Ctrl+Minus stays Ctrl+Minus.
TEST_F(SymRepeat, a_ctrl_minus_stays_ctrl_minus_when_caps_word_comes_on_afterwards) {
    down("i", 300);  // I held: Ctrl
    sym("p");        // minus
    up("i", 300);
    settled("CapsWord");
    forget();
    repeat();

    EXPECT_EQ(keys(), "Ctrl+Minus") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
    settled("CapsWord");  // off again
}

// The shifted semicolon is the colon of the Sym layer. It ends Caps Word, as
// punctuation does, and Repeat sends a colon.
TEST_F(SymRepeat, caps_word_then_the_colon_ends_the_word_and_repeat_sends_a_colon) {
    settled("CapsWord");
    settled("b");
    sym("d");  // colon
    EXPECT_EQ(keys(), "Shift+B Shift+;") << trace();

    forget();
    repeat();
    EXPECT_EQ(keys(), "Shift+;") << trace();

    settled("b");
    EXPECT_EQ(text(), "B::b") << trace();
}

TEST_F(SymRepeat, caps_word_then_the_semicolon_ends_the_word_and_repeat_sends_a_semicolon) {
    settled("CapsWord");
    settled("b");
    sym("v");  // semicolon
    forget();
    repeat();
    EXPECT_EQ(keys(), ";") << trace();

    settled("b");
    EXPECT_EQ(text(), "B;;b") << trace();
}

// ---------------------------------------------------------------------------
// Every position of the two symbol layers
// ---------------------------------------------------------------------------
// Whatever a position sends, Repeat sends the same. This reads the layout
// instead of naming it, so a symbol that moves, or a new one, is covered
// without touching this file.

struct Place {
    const char *thumb;  // "Space" for Sym, "r" for Num
    const char *key;
};

void PrintTo(const Place &place, std::ostream *os) {
    *os << (std::string(place.thumb) == "r" ? "num_" : "sym_") << place.key;
}

class SymbolPosition : public SymRepeat, public testing::WithParamInterface<Place> {};

TEST_P(SymbolPosition, after_a_delete_repeat_sends_exactly_what_the_position_sent) {
    const Place &p = GetParam();

    nav("h");
    forget();
    under(p.thumb, p.key);
    const std::string sent = keys();
    ASSERT_NE(sent, "") << "the position sent nothing\n" << trace();
    EXPECT_EQ(last_report(), "-") << trace();

    forget();
    repeat();

    EXPECT_EQ(keys(), sent) << "Repeat did not send what the position sent\n" << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

const Place places[] = {
    // Sym: the thirty keys of the two hands without the top inner right one,
    // which is switched off there.
    {"Space", "x"}, {"Space", "w"}, {"Space", "m"}, {"Space", "g"}, {"Space", "j"},
    {"Space", "s"}, {"Space", "c"}, {"Space", "n"}, {"Space", "t"}, {"Space", "k"},
    {"Space", "f"}, {"Space", "p"}, {"Space", "l"}, {"Space", "d"}, {"Space", "v"},
    {"Space", "Esc"}, {"Space", "Period"}, {"Space", "Comma"}, {"Space", "Apostrophe"},
    {"Space", "Magic"}, {"Space", "a"}, {"Space", "e"}, {"Space", "i"}, {"Space", "h"},
    {"Space", "More"}, {"Space", "u"}, {"Space", "o"}, {"Space", "y"}, {"Space", "b"},
    // Num: the right hand. The left hand is function keys, of which Repeat
    // remembers F3 alone, by an earlier decision.
    {"r", "Enter"}, {"r", "Esc"}, {"r", "Period"}, {"r", "Comma"}, {"r", "Apostrophe"},
    {"r", "Magic"}, {"r", "a"}, {"r", "e"}, {"r", "i"}, {"r", "h"},
    {"r", "More"}, {"r", "u"}, {"r", "o"}, {"r", "y"}, {"r", "b"},
};

std::string place_name(const testing::TestParamInfo<Place> &info) {
    return std::string(std::string(info.param.thumb) == "r" ? "num_" : "sym_") + info.param.key;
}

INSTANTIATE_TEST_SUITE_P(Both, SymbolPosition, testing::ValuesIn(places), place_name);

}  // namespace
