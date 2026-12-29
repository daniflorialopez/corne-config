// Repeat and Reverse Repeat around the Mouse layer. MOUSE design v1.1 of
// 29 December 2026.
//
//   - every pointer movement, scroll and click makes Repeat forget, H
//     included: the key, the modifiers that were remembered with it and a
//     Compose character alike, and it closes Reverse. The edit from before
//     the visit does not come back, and a click is never clicked again;
//   - a visit in which nothing is moved, scrolled or clicked leaves Repeat
//     what it had: getting in, getting out, and holding the precision thumb
//     are not actions. They do close Reverse, as Caps Word and a tapped Lang
//     do;
//   - a fresh key Repeat remembers puts everything back to normal;
//   - the Alt Repeat of the QWERTY route keeps QMK's own history, and is as
//     it was.
//
// The history is looked at two ways: directly, through the keymap's own
// variables while the layer is still on, and by what Repeat and Reverse send
// after it has been left.

#include "mouse.hpp"

#include <tuple>

namespace {

class MouseRepeat : public Mouse {
   public:
    void nav(const std::string &name) { under("Repeat", name); }
    void reverse() { nav("More"); }

    // Something for Repeat to hold.
    void remembered(const std::string &name) {
        if (name == "a_letter") {
            settled("b");
        } else if (name == "a_capital") {
            under("t", "b");
        } else if (name == "a_compose_character") {
            settled("c");
            settled("Arcane");
        } else if (name == "a_movement") {
            nav("a");
        } else if (name == "a_selection") {
            down("Repeat", 300);
            under("t", "a");
            up("Repeat", 300);
        } else if (name == "a_delete") {
            nav("h");
        } else if (name == "a_paste") {
            nav("g");
        } else {
            ADD_FAILURE() << "no such step: " << name;
        }
    }

    // Repeat's memory is blank, looked at directly.
    void expect_nothing_remembered() {
        EXPECT_EQ(vib_repeat_key(), KC_NO) << trace();
        EXPECT_EQ(vib_repeat_mods(), 0) << trace();
        EXPECT_FALSE(vib_repeat_compose()) << trace();
        EXPECT_FALSE(vib_reverse_open()) << trace();
    }
};

struct Held {
    const char *name;
    const char *replays;   // what Repeat sends for it
    const char *reverses;  // what Reverse sends for it, or ""
};

void PrintTo(const Held &held, std::ostream *os) {
    *os << held.name;
}

const Held helds[] = {
    {"a_letter", "B", ""},
    {"a_capital", "Shift+B", ""},
    {"a_compose_character", "Compose , C", ""},
    {"a_movement", "Left", "Right"},
    {"a_selection", "Shift+Left", "Shift+Right"},
    {"a_delete", "Del", ""},
    {"a_paste", "Shift+Ins", ""},
};

// ---------------------------------------------------------------------------
// A pointer movement, a scroll or a click makes Repeat forget
// ---------------------------------------------------------------------------

class MouseForgets : public MouseRepeat, public testing::WithParamInterface<std::tuple<Place, Held>> {};

// Something Repeat holds, into Mouse, one key of the layer, out again. The
// memory is blank from the moment the key goes down -- looked at with the
// layer still on -- and afterwards Repeat sends nothing, twice, and Reverse
// sends nothing. Then a letter, and Repeat is back to normal.
TEST_P(MouseForgets, repeat_and_reverse_send_nothing_after_it) {
    const Place &place = std::get<0>(GetParam());
    const Held  &held  = std::get<1>(GetParam());

    remembered(held.name);
    ASSERT_TRUE(vib_repeat_key() != KC_NO || vib_repeat_compose()) << "nothing was remembered to begin with\n" << trace();

    mouse_on();
    down(place.name, 60);
    expect_nothing_remembered();
    up(place.name, 300);
    expect_nothing_remembered();
    mouse_off();
    expect_nothing_remembered();

    forget();
    repeat();
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << "Repeat reached back past the mouse key, or repeated it\n" << trace();
    repeat();
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << "the second Repeat sent something\n" << trace();
    reverse();
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << "Reverse Repeat sent something\n" << trace();

    settled("x");
    repeat();
    EXPECT_EQ(chords(), "X X") << "a fresh key did not put Repeat back to normal\n" << trace();
    expect_at_rest();
}

std::string forgets_name(const testing::TestParamInfo<std::tuple<Place, Held>> &info) {
    return std::string(std::get<0>(info.param).name) + "_after_" + std::get<1>(info.param).name;
}

INSTANTIATE_TEST_SUITE_P(Each, MouseForgets, testing::Combine(testing::ValuesIn(assigned_places()), testing::ValuesIn(helds)), forgets_name);

// What was seen on the keyboard on 29 December, the other way round from the
// old simulator: a click, out with J, Repeat. One click, not two.
TEST_F(MouseRepeat, a_click_is_never_clicked_again_by_repeat) {
    for (const char *button : {kClick, kDrag, kRightClick, kMiddle}) {
        under("Sys", "j");
        settled(button);
        mouse_off();
        repeat();
        repeat();
    }

    EXPECT_EQ(buttons(), "Button1 | - | Button1 | - | Button2 | - | Button3 | -") << trace();
    EXPECT_EQ(reports(), "") << trace();
    expect_at_rest();
}

// The modifiers that were remembered go with the key: a selection made with
// Shift, then a click. Nothing of it is left, not the Left and not the Shift.
TEST_F(MouseRepeat, the_remembered_modifiers_go_with_the_key) {
    remembered("a_selection");
    ASSERT_EQ(vib_repeat_key(), KC_LEFT) << trace();
    ASSERT_NE(vib_repeat_mods(), 0) << trace();

    mouse_on();
    settled(kClick);
    expect_nothing_remembered();
    mouse_off();

    forget();
    repeat();
    EXPECT_EQ(reports(), "") << trace();
    expect_at_rest();
}

// A modifier of the left hand held with the click changes nothing about
// that: Shift+click is not remembered either.
TEST_F(MouseRepeat, a_click_with_a_modifier_is_not_remembered_either) {
    remembered("a_delete");
    mouse_on();
    down("t", 300);
    settled(kClick);
    up("t", 300);
    expect_nothing_remembered();
    mouse_off();

    forget();
    repeat();
    EXPECT_EQ(reports(), "") << trace();
    expect_at_rest();
}

// A letter typed with the left hand while the layer is on is remembered like
// any letter, also after a click.
TEST_F(MouseRepeat, a_letter_typed_in_the_layer_is_remembered_as_usual) {
    remembered("a_delete");
    mouse_on();
    settled(kClick);
    settled("x");
    mouse_off();

    forget();
    repeat();
    EXPECT_EQ(chords(), "X") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// A visit with no movement, scroll or click
// ---------------------------------------------------------------------------

class MouseKeeps : public MouseRepeat, public testing::WithParamInterface<std::tuple<Held, const char *>> {
   public:
    void visit(const std::string &how) {
        if (how == "in_and_out") {
            under("Sys", "j");
            settled("j");
        } else if (how == "by_the_right_sys_key") {
            under("SysRight", "j");
            settled("j");
        } else if (how == "out_by_sys_j") {
            under("Sys", "j");
            under("SysRight", "j");
        } else if (how == "with_the_precision_thumb_held") {
            under("Sys", "j");
            down(kPrecise, 600);
            up(kPrecise, 300);
            settled(kPrecise);
            settled("j");
        } else if (how == "twice") {
            under("Sys", "j");
            settled("j");
            under("Sys", "j");
            settled("j");
        } else {
            ADD_FAILURE() << "no such visit: " << how;
        }
        EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
    }
};

// Something Repeat holds, into Mouse and out again with nothing moved,
// scrolled or clicked. The memory is the same before and after, and Repeat
// sends what it would have sent. Reverse is closed by the visit, as it is by
// Caps Word or a tapped Lang; Repeat still goes the original way after it.
TEST_P(MouseKeeps, repeat_still_has_what_it_had) {
    const Held       &held = std::get<0>(GetParam());
    const std::string how  = std::get<1>(GetParam());

    remembered(held.name);
    const uint16_t key     = vib_repeat_key();
    const uint8_t  mods    = vib_repeat_mods();
    const bool     compose = vib_repeat_compose();

    forget();
    visit(how);
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << "the visit itself sent something\n" << trace();
    EXPECT_EQ(vib_repeat_key(), key) << trace();
    EXPECT_EQ(vib_repeat_mods(), mods) << trace();
    EXPECT_EQ(vib_repeat_compose(), compose) << trace();
    EXPECT_FALSE(vib_reverse_open()) << trace();

    forget();
    reverse();
    EXPECT_EQ(chords(), "") << "Reverse Repeat reached back across the visit\n" << trace();

    repeat();
    EXPECT_EQ(chords(), held.replays) << trace();
    repeat();
    EXPECT_EQ(chords(), std::string(held.replays) + " " + held.replays) << trace();
    expect_at_rest();
}

std::string keeps_name(const testing::TestParamInfo<std::tuple<Held, const char *>> &info) {
    return std::string(std::get<0>(info.param).name) + "_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, MouseKeeps, testing::Combine(testing::ValuesIn(helds), testing::Values("in_and_out", "by_the_right_sys_key", "out_by_sys_j", "with_the_precision_thumb_held", "twice")), keeps_name);

// Before the visit Reverse works as ever, and a movement made after it is
// reversible again: only the visit itself closes it.
TEST_F(MouseRepeat, reverse_works_again_for_a_movement_made_after_the_visit) {
    nav("a");
    reverse();
    EXPECT_EQ(chords(), "Left Right") << trace();

    under("Sys", "j");
    settled("j");

    forget();
    nav("a");
    reverse();
    EXPECT_EQ(chords(), "Left Right") << trace();
    expect_at_rest();
}

// The visit is no action for the adaptive keys either way round: it closes
// the context, like every press that is not an adaptive key.
TEST_F(MouseRepeat, a_visit_closes_the_adaptive_context) {
    settled("t");
    under("Sys", "j");
    settled("j");
    settled("Magic");

    EXPECT_EQ(text(), "t") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// The Alt Repeat of the QWERTY route
// ---------------------------------------------------------------------------

// Alt Repeat is QMK's own key with QMK's own history, and nothing here has
// touched it. A visit with nothing done leaves it the Left it had: it still
// answers with a Right.
TEST_F(MouseRepeat, alt_repeat_keeps_its_own_history_across_an_empty_visit) {
    vib_default_layer("QWERTY");
    under("r", "a");  // Nav + Left
    ASSERT_EQ(chords(), "Left") << trace();
    const uint16_t before = vib_qmk_last_key();

    under("Sys", "j");
    down(kPrecise, 300);
    up(kPrecise, 300);
    settled("j");
    EXPECT_EQ(vib_qmk_last_key(), before) << trace();

    forget();
    under("r", "Repeat");
    EXPECT_EQ(chords(), "Right") << trace();
    expect_at_rest();
}

// In QMK's history a pointer movement is a key like any other, with an
// opposite of its own: after a movement to the right, Alt Repeat nudges the
// pointer to the left. That is QMK's doing and is as it was before; it is
// pinned here so that a change to it is seen.
TEST_F(MouseRepeat, alt_repeat_answers_a_pointer_movement_as_qmk_always_has) {
    vib_default_layer("QWERTY");
    under("Sys", "j");
    settled(kRight);
    settled("j");

    forget();
    under("r", "Repeat");
    EXPECT_EQ(mouse(), "Left") << trace();
    EXPECT_EQ(reports(), "") << trace();
    expect_still();
    expect_at_rest();
}

}  // namespace
