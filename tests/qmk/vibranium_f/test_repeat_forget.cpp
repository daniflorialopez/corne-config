// Event-level tests for the two Repeat behaviours the SYM v1 report left open
// (its section 7), fixed on top of that round:
//
//   - Repeat reached back past a key it does not remember. Delete, Enter,
//     Repeat deleted again; a paste, Esc, Repeat pasted again. Now every key
//     press is either remembered or makes Repeat forget, so after Enter, Esc,
//     a function key or anything else it cannot replay it sends nothing until
//     a new key is remembered. The presses that are not actions leave the
//     memory alone: a modifier, a layer held or one-shot, Caps Word, an
//     adaptive key with nothing to do, Repeat and Reverse.
//
//   - A character that Period, Comma or Apostrophe chose by Shift was repeated
//     with whatever Shift was down at the Repeat: Shift held, Period, Repeat
//     was "/?". Now it is the character again, Shift or no Shift.
//
// Like the other files here these drive the matrix through QMK's own
// tap-hold, combo, Caps Word and layer code with the keymap.c and config.h
// that get flashed. Every step is settled: 60 ms down, 300 ms before the next
// key, and a layer thumb or a home-row modifier is a hold for 300 ms before
// its key goes down.
//
// "Nothing" is checked on the reports, not on the text: a stray Delete, a
// second Ctrl+X or a modifier that only flickers leaves no text behind.
//
// Keys carry their base-layer names. On the Num layer "j" is F5; on the Sys
// layer "s" is Mute and "v" is the Compose key.

#include "events.hpp"

#include <cstring>
#include <tuple>

namespace {

class RepeatForget : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    // One key under a layer key that is already a hold when the key goes
    // down, and released long before anything else happens.
    void under(const std::string &holder, const std::string &name) {
        down(holder, 300);
        settled(name);
        up(holder, 300);
    }

    void nav(const std::string &name) {
        under("Repeat", name);
    }

    void sym(const std::string &name) {
        under("Space", name);
    }

    void num(const std::string &name) {
        under("r", name);
    }

    void sys(const std::string &name) {
        under("Sys", name);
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

    // Something for Repeat to hold.
    void remembered(const std::string &name) {
        if (name == "a_letter") {
            settled("b");
        } else if (name == "an_arcane_character") {
            settled("a");
            settled("Arcane");
        } else if (name == "a_lang_character") {
            lang("Enter");
        } else if (name == "a_symbol") {
            sym("j");  // percent
        } else if (name == "a_slash_chosen_by_shift") {
            under("t", "Period");
        } else if (name == "delete") {
            nav("h");
        } else if (name == "cut") {
            nav("x");
        } else if (name == "paste") {
            nav("g");
        } else if (name == "undo") {
            nav("w");
        } else if (name == "a_word_jump") {
            nav("u");
        } else {
            ADD_FAILURE() << "no such step: " << name;
        }
    }

    void press(const std::string &layer, const std::string &name) {
        if (layer == "BASE") {
            settled(name);
        } else if (layer == "NUM") {
            num(name);
        } else if (layer == "SYM") {
            sym(name);
        } else if (layer == "SYS") {
            sys(name);
        } else {
            ADD_FAILURE() << "no such layer: " << layer;
        }
    }
};

// ---------------------------------------------------------------------------
// A key Repeat cannot replay makes it forget
// ---------------------------------------------------------------------------

struct Held {
    const char *name;
    const char *replays;  // what Repeat sends for it while it is remembered
};

void PrintTo(const Held &held, std::ostream *os) {
    *os << held.name;
}

const Held helds[] = {
    {"a_letter", "B"},
    {"an_arcane_character", "Compose ' A"},
    {"a_lang_character", "Compose ' A"},
    {"a_symbol", "Shift+5"},
    {"a_slash_chosen_by_shift", "/"},
    {"delete", "Del"},
    {"cut", "Ctrl+X"},
    {"paste", "Shift+Ins"},
    {"undo", "Ctrl+Z"},
    {"a_word_jump", "Ctrl+Left"},
};

struct Blocker {
    const char *name;
    const char *layer;
    const char *key;
};

void PrintTo(const Blocker &blocker, std::ostream *os) {
    *os << blocker.name;
}

// Keys that do something on the host, or change what the keyboard is, and
// that Repeat has never replayed. The dead position is Sym + Enter, which
// sends nothing at all.
const Blocker blockers[] = {
    {"enter", "BASE", "Enter"},
    {"escape", "BASE", "Esc"},
    {"f5", "NUM", "j"},
    {"f9", "NUM", "t"},
    {"print_screen", "SYS", "Enter"},
    {"num_lock", "SYS", "d"},
    {"mute", "SYS", "s"},
    {"play", "SYS", "a"},
    {"the_compose_key", "SYS", "v"},
    {"the_mouse_toggle", "SYS", "j"},
    {"a_dead_position", "SYM", "Enter"},
};

class Forgets : public RepeatForget, public testing::WithParamInterface<std::tuple<Blocker, Held>> {
   public:
    void block() {
        const Blocker &b = std::get<0>(GetParam());
        press(b.layer, b.key);
    }

    // Leave the keyboard and the host model as they were found: the Compose
    // key has opened a sequence, and the toggle has left the Mouse layer on.
    void tidy() {
        const std::string name = std::get<0>(GetParam()).name;
        if (name == "the_compose_key") {
            settled("Apostrophe");
            settled("a");
        } else if (name == "the_mouse_toggle") {
            sys("j");
            EXPECT_FALSE(vib_layer_on("MOUSE"));
        }
    }
};

// Something Repeat holds, then the key, then Repeat: nothing. Not the thing
// from before the key. Reverse sends nothing either.
TEST_P(Forgets, repeat_sends_nothing_after_it_and_neither_does_reverse) {
    remembered(std::get<1>(GetParam()).name);
    block();

    forget();
    repeat();
    EXPECT_EQ(reports(), "") << "Repeat reached back past the key\n" << trace();

    repeat();
    EXPECT_EQ(reports(), "") << "The second Repeat reached back past the key\n" << trace();

    reverse();
    EXPECT_EQ(reports(), "") << "Reverse Repeat sent something\n" << trace();

    tidy();
}

std::string forgets_name(const testing::TestParamInfo<std::tuple<Blocker, Held>> &info) {
    return std::string(std::get<0>(info.param).name) + "__after_" + std::get<1>(info.param).name;
}

INSTANTIATE_TEST_SUITE_P(Each, Forgets, testing::Combine(testing::ValuesIn(blockers), testing::ValuesIn(helds)), forgets_name);

class ForgetsOnce : public Forgets {};

// It is not switched off: the next key that Repeat does remember is repeated
// as ever, and so is a command.
TEST_P(ForgetsOnce, a_key_pressed_afterwards_is_remembered_again) {
    nav("h");
    block();
    tidy();

    settled("b");
    forget();
    repeat();
    EXPECT_EQ(chords(), "B") << trace();

    nav("h");
    forget();
    repeat();
    EXPECT_EQ(chords(), "Del") << trace();
}

// With nothing remembered at all the key changes nothing: still nothing.
TEST_P(ForgetsOnce, from_a_cold_start_there_is_still_nothing) {
    block();
    forget();
    repeat();
    EXPECT_EQ(reports(), "") << trace();
    tidy();
}

std::string forgets_once_name(const testing::TestParamInfo<std::tuple<Blocker, Held>> &info) {
    return std::get<0>(info.param).name;
}

INSTANTIATE_TEST_SUITE_P(Each, ForgetsOnce, testing::Combine(testing::ValuesIn(blockers), testing::Values(helds[0])), forgets_once_name);

// The keys themselves are sent as before.
TEST_F(RepeatForget, the_keys_themselves_are_sent_as_before) {
    settled("Enter");
    settled("Esc");
    num("j");
    num("t");

    EXPECT_EQ(chords(), "Enter Esc F5 F9") << trace();
}

// The two sentences of the report: "Delete, Enter, Repeat deletes again;
// Paste, Esc, Repeat pastes again."
TEST_F(RepeatForget, delete_enter_repeat_deletes_once) {
    nav("h");
    settled("Enter");
    repeat();

    EXPECT_EQ(chords(), "Del Enter") << trace();
}

TEST_F(RepeatForget, paste_escape_repeat_pastes_once) {
    nav("g");
    settled("Esc");
    repeat();

    EXPECT_EQ(chords(), "Shift+Ins Esc") << trace();
}

// Cut, Enter, Repeat: in an editor that cuts the whole line when nothing is
// selected, the second Ctrl+X took a line with it.
TEST_F(RepeatForget, cut_enter_repeat_cuts_once) {
    nav("x");
    settled("Enter");
    repeat();

    EXPECT_EQ(chords(), "Ctrl+X Enter") << trace();
}

// Text is no different: the letter before the Enter is not typed again on the
// new line.
TEST_F(RepeatForget, a_letter_enter_repeat_types_the_letter_once) {
    settled("b");
    settled("Enter");
    repeat();
    settled("y");

    EXPECT_EQ(text(), "b\ny") << trace();
}

// F3 is the one function key Repeat remembers, for find-next. It still is.
TEST_F(RepeatForget, f3_is_still_remembered) {
    nav("h");
    num("m");  // F3
    forget();
    repeat();

    EXPECT_EQ(chords(), "F3") << trace();
}

// Tab has always been remembered, and still is.
TEST_F(RepeatForget, tab_is_still_remembered) {
    nav("h");
    settled("Tab");
    forget();
    repeat();

    EXPECT_EQ(chords(), "Tab") << trace();
}

// ---------------------------------------------------------------------------
// Presses that are not actions leave the memory alone
// ---------------------------------------------------------------------------

struct Passive {
    const char *name;
};

void PrintTo(const Passive &passive, std::ostream *os) {
    *os << passive.name;
}

const Passive passives[] = {
    {"shift_held_and_let_go"},
    {"ctrl_held_and_let_go"},
    {"a_modifier_of_the_nav_layer"},
    {"sym_held_and_let_go"},
    {"num_held_and_let_go"},
    {"nav_held_and_let_go"},
    {"sys_held_and_let_go"},
    {"caps_word_on_and_off"},
    {"repeat_itself"},
};

const Held kept[] = {
    {"a_lang_character", "Compose ' A"},
    {"a_symbol", "Shift+5"},
    {"a_slash_chosen_by_shift", "/"},
    {"delete", "Del"},
    {"cut", "Ctrl+X"},
    {"paste", "Shift+Ins"},
};

class Keeps : public RepeatForget, public testing::WithParamInterface<std::tuple<Passive, Held>> {
   public:
    void passive(const std::string &name) {
        if (name == "shift_held_and_let_go") {
            down("t", 300);
            up("t", 300);
        } else if (name == "ctrl_held_and_let_go") {
            down("i", 300);
            up("i", 300);
        } else if (name == "a_modifier_of_the_nav_layer") {
            nav("c");  // Ctrl, as a plain modifier key
        } else if (name == "sym_held_and_let_go") {
            down("Space", 300);
            up("Space", 300);
        } else if (name == "num_held_and_let_go") {
            down("r", 300);
            up("r", 300);
        } else if (name == "nav_held_and_let_go") {
            down("Repeat", 300);
            up("Repeat", 300);
        } else if (name == "sys_held_and_let_go") {
            down("Sys", 300);
            up("Sys", 300);
        } else if (name == "caps_word_on_and_off") {
            settled("CapsWord");
            settled("CapsWord");
        } else if (name == "repeat_itself") {
            repeat();
        } else {
            ADD_FAILURE() << "no such step: " << name;
        }
    }
};

// Something Repeat holds, then a press that is no action, then Repeat: the
// thing it held, as if nothing had been pressed in between.
TEST_P(Keeps, repeat_still_sends_what_it_held) {
    const Passive &p = std::get<0>(GetParam());
    const Held    &h = std::get<1>(GetParam());
    remembered(h.name);
    passive(p.name);
    forget();
    repeat();

    EXPECT_EQ(chords(), h.replays) << "Repeat lost what it held\n" << trace();
    EXPECT_EQ(last_report(), "-") << trace();
}

std::string keeps_name(const testing::TestParamInfo<std::tuple<Passive, Held>> &info) {
    return std::string(std::get<0>(info.param).name) + "__after_" + std::get<1>(info.param).name;
}

INSTANTIATE_TEST_SUITE_P(Each, Keeps, testing::Combine(testing::ValuesIn(passives), testing::ValuesIn(kept)), keeps_name);

// Caps Word is a kind of Shift, and like Shift it is no action: the letter
// before it is still repeated, as a capital now that Caps Word is on.
TEST_F(RepeatForget, a_letter_then_caps_word_then_repeat_is_the_letter_as_a_capital) {
    settled("b");
    settled("CapsWord");
    forget();
    repeat();
    EXPECT_EQ(chords(), "Shift+B") << trace();

    settled("Space");  // ends Caps Word
    EXPECT_EQ(text(), "bB ") << trace();
}

// A tapped Lang is a layer waiting for its key, not an action.
TEST_F(RepeatForget, a_tapped_lang_leaves_the_memory_alone) {
    nav("h");
    settled("Lang");
    forget();
    repeat();
    EXPECT_EQ(chords(), "Del") << "Repeat lost what it held\n" << trace();

    // Whatever the one-shot layer does after a Repeat, it has not changed
    // here: spend it if it is still armed.
    if (vib_layer_on("LANG")) {
        settled("Enter");
    }
}

// Reverse never writes to the memory, and it is no action for Repeat.
TEST_F(RepeatForget, reverse_leaves_the_memory_alone) {
    nav("u");
    reverse();
    forget();
    repeat();

    EXPECT_EQ(chords(), "Ctrl+Left") << trace();
}

// An adaptive key with nothing to act on types nothing and is no action. A
// command leaves no context behind, so after one all three have nothing.
TEST_F(RepeatForget, an_adaptive_key_with_nothing_to_do_leaves_the_memory_alone) {
    for (const char *adaptive : {"Magic", "More", "Arcane"}) {
        nav("h");
        forget();
        settled(adaptive);
        EXPECT_EQ(reports(), "") << adaptive << " typed something\n" << trace();

        repeat();
        EXPECT_EQ(chords(), "Del") << "Repeat lost what it held after " << adaptive << "\n" << trace();
    }
}

// An adaptive key that does type something writes its own memory, as before.
TEST_F(RepeatForget, an_adaptive_key_that_types_is_remembered_as_before) {
    nav("h");
    settled("t");
    settled("Magic");  // th
    forget();
    repeat();

    EXPECT_EQ(chords(), "H") << trace();
    EXPECT_EQ(text(), "thh") << trace();
}

// ---------------------------------------------------------------------------
// Period, Comma, Apostrophe: the chosen character, whatever Shift does now
// ---------------------------------------------------------------------------

class RepeatChosen : public RepeatForget {};

// The case the SYM report pinned as "/?": Shift held, Period, Repeat with the
// Shift still down. The Shift is lifted for the slash and put back, exactly as
// the Period key itself does it.
TEST_F(RepeatChosen, shift_held_period_repeat_is_two_slashes) {
    down("t", 300);
    settled("Period");
    EXPECT_EQ(chords(), "/") << trace();
    const std::string typed = reports();

    forget();
    repeat();

    EXPECT_EQ(chords(), "/") << "Repeat sent the slash with the held Shift\n" << trace();
    EXPECT_EQ(reports(), "- | / | - | Shift") << trace();
    EXPECT_EQ(last_report(), "Shift") << "the held Shift was not put back\n" << trace();

    up("t", 300);
    EXPECT_EQ(text(), "//") << trace();
    EXPECT_EQ(last_report(), "-") << trace();
    EXPECT_NE(typed.find("- | / | - | Shift"), std::string::npos) << "the key itself: " << typed;
}

// The Shift is still the user's afterwards: the next letter is a capital.
TEST_F(RepeatChosen, the_held_shift_still_works_for_the_next_letter) {
    down("t", 300);
    settled("Period");
    repeat();
    settled("b");
    up("t", 300);

    EXPECT_EQ(chords(), "/ / Shift+B") << trace();
    EXPECT_EQ(text(), "//B") << trace();
}

TEST_F(RepeatChosen, with_the_right_hand_shift_as_well) {
    down("a", 300);
    settled("Period");
    forget();
    repeat();
    EXPECT_EQ(chords(), "/") << trace();

    up("a", 300);
    EXPECT_EQ(text(), "//") << trace();
}

// The other way round: the plain character, then Repeat with Shift held. It
// is the character that was typed, not the other one of the key and not the
// host's shifted one.
TEST_F(RepeatChosen, period_then_repeat_with_shift_held_is_two_periods) {
    settled("Period");
    down("t", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), ".") << "Repeat sent the period with the held Shift\n" << trace();

    up("t", 300);
    EXPECT_EQ(text(), "..") << trace();
}

TEST_F(RepeatChosen, comma_then_repeat_with_shift_held_is_two_commas) {
    settled("Comma");
    down("t", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), ",") << "Repeat sent the comma with the held Shift\n" << trace();

    up("t", 300);
    EXPECT_EQ(text(), ",,") << trace();
}

TEST_F(RepeatChosen, apostrophe_then_repeat_with_shift_held_is_two_apostrophes) {
    settled("Apostrophe");
    down("t", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), "'") << "Repeat sent the apostrophe with the held Shift\n" << trace();

    up("t", 300);
    EXPECT_EQ(text(), "''") << trace();
}

// The shifted characters of Comma and Apostrophe carry their Shift in the
// keycode, so these two came out right before as well.
TEST_F(RepeatChosen, shift_held_comma_repeat_is_two_question_marks) {
    down("t", 300);
    settled("Comma");
    repeat();
    up("t", 300);

    EXPECT_EQ(text(), "??") << trace();
}

TEST_F(RepeatChosen, shift_held_apostrophe_repeat_is_two_double_quotes) {
    down("t", 300);
    settled("Apostrophe");
    repeat();
    up("t", 300);

    EXPECT_EQ(text(), "\"\"") << trace();
}

// A shortcut made with the key is repeated as the shortcut it sent, with both
// modifiers still down: Ctrl+Shift+Period is Ctrl+Slash, twice.
TEST_F(RepeatChosen, ctrl_shift_period_still_held_is_repeated_as_the_ctrl_slash_it_sent) {
    down("c", 300);  // Ctrl
    down("t", 300);  // and Shift
    settled("Period");
    EXPECT_EQ(chords(), "Ctrl+/") << trace();

    forget();
    repeat();
    EXPECT_EQ(chords(), "Ctrl+/") << "Repeat did not send the shortcut as it was sent\n" << trace();
    EXPECT_EQ(last_report(), "Ctrl+Shift") << trace();

    up("t", 300);
    up("c", 300);
}

// Only Shift is set aside. A Ctrl held at the Repeat is added, as for any
// key: Period, then Ctrl+Repeat, is Ctrl+Period.
TEST_F(RepeatChosen, a_ctrl_held_at_the_repeat_is_still_added) {
    settled("Period");
    down("c", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), "Ctrl+.") << trace();

    up("c", 300);
}

// Not changed: every other key. A letter repeated with Shift held is a
// capital, and "=" from the Sym layer repeated with Shift held is "+".
TEST_F(RepeatChosen, a_letter_repeated_with_shift_held_is_still_a_capital) {
    settled("b");
    down("t", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), "Shift+B") << trace();

    up("t", 300);
    EXPECT_EQ(text(), "bB") << trace();
}

TEST_F(RepeatChosen, a_sym_layer_character_repeated_with_shift_held_is_still_shifted) {
    sym("k");  // =
    down("t", 300);
    forget();
    repeat();
    up("t", 300);

    EXPECT_EQ(text(), "=+") << trace();
}

// The setting-aside belongs to the character, not to Repeat: a later key
// takes it away again.
TEST_F(RepeatChosen, a_letter_typed_after_the_slash_is_repeated_with_the_held_shift) {
    under("t", "Period");  // slash
    settled("b");
    down("t", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), "Shift+B") << trace();

    up("t", 300);
}

// And so does a character an adaptive key typed. Period, Magic is "./": the
// slash is the rule's, and it is repeated like any character a rule types.
TEST_F(RepeatChosen, a_slash_typed_by_a_rule_after_the_period_is_repeated_like_any_rule_character) {
    settled("Period");
    settled("Magic");
    EXPECT_EQ(text(), "./") << trace();

    down("t", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), "Shift+/") << trace();

    up("t", 300);
    EXPECT_EQ(text(), "./?") << trace();
}

// Forgetting takes the setting-aside with it: slash, Enter, a letter, Repeat
// with Shift held is the letter as a capital.
TEST_F(RepeatChosen, forgetting_the_slash_leaves_nothing_of_it_behind) {
    under("t", "Period");
    settled("Enter");
    settled("b");
    down("t", 300);
    forget();
    repeat();
    EXPECT_EQ(chords(), "Shift+B") << trace();

    up("t", 300);
}

// ---------------------------------------------------------------------------
// At typing speed
// ---------------------------------------------------------------------------
// Everything above is settled. These are not: taps of 40 ms that are 50 ms
// apart, and keys rolled into each other, so that QMK decides the Repeat
// thumb and the home-row Shift while other keys are still on their way.

TEST_F(RepeatForget, at_typing_speed_delete_enter_repeat_deletes_once) {
    nav("h");
    type({"Enter", "Repeat"});

    EXPECT_EQ(chords(), "Del Enter") << trace();
}

TEST_F(RepeatForget, at_typing_speed_a_letter_enter_repeat_types_the_letter_once) {
    type({"b", "Enter", "Repeat", "y"});

    EXPECT_EQ(text(), "b\ny") << trace();
}

// Enter still down when the Repeat thumb goes down, and let go first.
TEST_F(RepeatForget, repeat_rolled_out_of_enter_sends_nothing) {
    nav("h");
    down("Enter", 30);
    down("Repeat", 40);
    up("Enter", 30);
    up("Repeat", 300);

    EXPECT_EQ(chords(), "Del Enter") << trace();
}

// The Repeat thumb tapped while Esc is being typed after a paste.
TEST_F(RepeatForget, at_typing_speed_paste_escape_repeat_pastes_once) {
    nav("g");
    type({"Esc", "Repeat", "Repeat"});

    EXPECT_EQ(chords(), "Shift+Ins Esc") << trace();
}

// The Shift is decided by the Period itself: T goes down, Period is tapped
// inside T's tapping term from the other hand, then Repeat, and only then
// does T come up. This is "//" typed in one movement.
TEST_F(RepeatChosen, at_typing_speed_shift_period_repeat_is_two_slashes) {
    pause();
    down("t", 60);
    tap("Period");
    tap("Repeat");
    up("t", 300);

    EXPECT_EQ(chords(), "/ /") << trace();
    EXPECT_EQ(text(), "//") << trace();
}

// And three: Repeat twice under the one Shift.
TEST_F(RepeatChosen, at_typing_speed_shift_period_repeat_repeat_is_three_slashes) {
    pause();
    down("t", 60);
    type({"Period", "Repeat", "Repeat"});
    up("t", 300);

    EXPECT_EQ(text(), "///") << trace();
}

}  // namespace
