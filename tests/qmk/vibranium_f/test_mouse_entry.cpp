// The second way into the Mouse layer, on trial: hold the Repeat/Nav thumb
// until Nav is on, tap R, let the thumb go. MOUSE design v1.1 of 29 December
// 2026.
//
//   - the gesture: Mouse comes on, nothing is typed, the thumb that is still
//     down stays the Nav hold until it is let go, and the speed is ordinary;
//   - where its line is, to the millisecond: Nav has to be on before R goes
//     down, and R has to be a tap;
//   - everything that must NOT open Mouse, and what each of those does
//     instead, which is what it did before: an R held for Num, an R after
//     another key, an R rolled with another key, the thumb let go first, a
//     modifier, another layer, the Sys lock, QWERTY, swapped hands;
//   - Repeat, Reverse Repeat and the adaptive keys around it.
//
// "r" is the left inner thumb and "Repeat" the right inner one, whatever
// layer is active. Sys + J, the first way in, is in test_mouse.cpp.

#include "mouse.hpp"

#include <tuple>

namespace {

class MouseEntry : public Mouse {
   public:
    // The gesture, unhurried: the thumb down for 300 ms, R tapped, and the
    // thumb let go.
    void enter() {
        down("Repeat", 300);
        down("r", 60);
        up("r", 100);
        up("Repeat", 300);
    }

    void expect_no_mouse() {
        EXPECT_FALSE(vib_layer_on("MOUSE")) << "the layer came on\n" << trace();
    }
};

// ---------------------------------------------------------------------------
// The gesture
// ---------------------------------------------------------------------------

// Nav held, R tapped, Nav let go: Mouse is on and nothing at all reached the
// host -- no r, no Repeat of the x from before, no F24. J leaves, as always.
TEST_F(MouseEntry, nav_then_a_tap_of_r_opens_mouse_and_types_nothing) {
    settled("x");
    forget();
    enter();

    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    EXPECT_EQ(text(), "x") << trace();

    mouse_off();
    expect_at_rest();
}

// Step by step. Mouse comes on when R is let go, which is when QMK knows it
// for a tap. The thumb is still down then and still holds Nav; letting it go
// ends Nav and sends nothing.
TEST_F(MouseEntry, the_thumb_that_is_still_down_is_still_the_nav_hold) {
    down("Repeat", 300);
    ASSERT_TRUE(vib_layer_on("NAV")) << trace();
    down("r", 60);
    EXPECT_FALSE(vib_layer_on("MOUSE")) << "on the press already\n" << trace();
    up("r", 100);
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
    EXPECT_TRUE(vib_layer_on("NAV")) << trace();

    // Nav is still there for the left hand: X is Cut.
    settled("x");
    EXPECT_EQ(chords(), "Ctrl+X") << trace();

    forget();
    up("Repeat", 300);
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << "letting the thumb go sent something\n" << trace();

    mouse_off();
    expect_at_rest();
}

// The speed is the ordinary one, also while the thumb of the gesture is
// still down: that thumb is Nav, not the precision thumb. Only a fresh press
// of it is.
TEST_F(MouseEntry, the_speed_is_ordinary_and_only_a_fresh_press_is_precise) {
    down("Repeat", 300);
    down("r", 60);
    up("r", 100);
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();

    EXPECT_EQ(mk_max_speed, MOUSEKEY_MAX_SPEED) << trace();
    down(kRight, 60);
    up(kRight, 100);
    EXPECT_EQ(steps('x'), ordinary_steps(0, 4)) << "with the thumb of the gesture still down\n" << trace();
    up("Repeat", 300);

    forget();
    down(kRight, 60);
    up(kRight, 100);
    EXPECT_EQ(steps('x'), ordinary_steps(0, 4)) << trace();

    forget();
    down(kPrecise, 100);
    down(kRight, 60);
    up(kRight, 100);
    up(kPrecise, 300);
    EXPECT_EQ(steps('x'), "1 1 1 1") << trace();
    EXPECT_EQ(reports(), "") << trace();

    mouse_off();
    expect_at_rest();
}

// Once in, R is R again: a tap of it types one r, pressed and released, and
// the layer stays. So does a second R under the very thumb of the gesture.
TEST_F(MouseEntry, the_next_r_is_an_r) {
    down("Repeat", 300);
    settled("r");
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
    settled("r");
    up("Repeat", 300);
    settled("r");

    EXPECT_EQ(reports(), "R | - | R | -") << trace();
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();

    mouse_off();
    expect_at_rest();
}

// Both ways out work after this way in, and both ways in after either.
TEST_F(MouseEntry, j_and_sys_j_both_leave_it) {
    enter();
    settled("j");
    expect_no_mouse();

    enter();
    under("SysRight", "j");
    expect_no_mouse();

    under("Sys", "j");
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
    settled("j");

    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    expect_at_rest();
}

// Release on key-up holds after this way in as after Sys + J: a button held
// across the exit comes up with its own key, once, U and H alike.
TEST_F(MouseEntry, a_button_held_across_the_exit_comes_up_with_its_own_key) {
    for (const char *button : {kClick, kDrag}) {
        enter();
        forget();
        down(button, 200);
        down(kRight, 200);
        up(kRight, 100);
        settled("j");
        expect_no_mouse();
        EXPECT_EQ(last_mouse(), "Button1") << button << ": dropped at the exit\n" << trace();

        up(button, 300);
        EXPECT_EQ(buttons(), "Button1 | -") << button << "\n" << trace();
        EXPECT_EQ(reports(), "") << button << "\n" << trace();
        expect_still();
    }
    expect_at_rest();
}

// Out again with J while the thumb of the gesture is still down. Mouse goes,
// the thumb is still holding Nav, and letting it go ends Nav and sends
// nothing.
TEST_F(MouseEntry, leaving_with_the_thumb_of_the_gesture_still_down) {
    down("Repeat", 300);
    settled("r");
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
    settled("j");
    expect_no_mouse();
    EXPECT_TRUE(vib_layer_on("NAV")) << trace();

    settled("a");
    up("Repeat", 300);

    EXPECT_EQ(reports(), "Left | -") << trace();
    EXPECT_EQ(mouse(), "") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Where the line is
// ---------------------------------------------------------------------------

class MouseEntryAfter : public MouseEntry, public testing::WithParamInterface<unsigned> {};

// R goes down so many milliseconds after the thumb. From the tapping term
// on, 250 ms, Nav was on before R arrived, and it is the gesture. Before
// that it is an r -- also when QMK goes on to make the thumb a hold, which a
// tap inside it does (Permissive Hold): that is typing that overlaps.
TEST_P(MouseEntryAfter, r_this_long_after_the_thumb) {
    const unsigned gap = GetParam();

    down("Repeat", gap);
    down("r", 60);
    up("r", 100);
    up("Repeat", 300);

    if (gap >= 250) {
        EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
        EXPECT_EQ(reports(), "") << trace();
        mouse_off();
    } else {
        expect_no_mouse();
        EXPECT_EQ(reports(), "R | -") << trace();
    }
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MouseEntryAfter, testing::Values(20u, 100u, 200u, 249u, 250u, 251u, 300u, 1000u, 5000u, 20000u));

class MouseEntryTap : public MouseEntry, public testing::WithParamInterface<unsigned> {};

// R is down for so many milliseconds under a settled Nav. Under the tapping
// term it is a tap and the gesture; from there on it is the Num hold it has
// always been, which sends nothing by itself.
TEST_P(MouseEntryTap, r_held_for_this_long) {
    const unsigned held = GetParam();

    down("Repeat", 300);
    down("r", held);
    const bool num = vib_layer_on("NUM");
    up("r", 100);
    up("Repeat", 300);

    EXPECT_EQ(reports(), "") << trace();
    if (held < 250) {
        EXPECT_FALSE(num) << trace();
        EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
        mouse_off();
    } else {
        // At exactly 250 ms QMK settles the hold in the same scan that lets
        // it go, so the layer is never seen on from out here.
        if (held > 250) EXPECT_TRUE(num) << trace();
        expect_no_mouse();
    }
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MouseEntryTap, testing::Values(10u, 30u, 100u, 249u, 250u, 251u, 400u, 2000u));

// ---------------------------------------------------------------------------
// What must not open it
// ---------------------------------------------------------------------------

// R held under Nav is the Num layer: A is 4 there, and Left on Nav.
TEST_F(MouseEntry, r_held_under_nav_is_still_the_num_hold) {
    down("Repeat", 300);
    down("r", 300);
    EXPECT_TRUE(vib_layer_on("NUM")) << trace();
    settled("a");
    up("r", 100);
    settled("a");
    up("Repeat", 300);

    EXPECT_EQ(chords(), "4 Left") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// The thumb let go BEFORE R is: QMK keeps Nav on until the R is settled, but
// the hand has left the gesture. An r, as before.
TEST_F(MouseEntry, the_thumb_let_go_before_r_is_an_r) {
    down("Repeat", 300);
    down("r", 60);
    up("Repeat", 60);
    up("r", 300);

    EXPECT_EQ(reports(), "R | -") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// The thumb let go before R goes down at all.
TEST_F(MouseEntry, the_thumb_let_go_before_r_goes_down_is_an_r) {
    down("Repeat", 300);
    up("Repeat", 40);
    settled("r");

    EXPECT_EQ(reports(), "R | -") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// R after navigation: the hold is no longer fresh.
TEST_F(MouseEntry, r_after_another_key_under_nav_is_an_r) {
    down("Repeat", 300);
    settled("a");
    settled("r");
    up("Repeat", 300);

    EXPECT_EQ(chords(), "Left R") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// Another key goes down while R is down and still undecided, and R comes up
// first: a roll. QMK types the r and then the other key; R was not a clean
// tap, so it is not the gesture -- and the other key is still Left, not the
// pointer.
TEST_F(MouseEntry, r_rolled_with_another_key_is_an_r) {
    down("Repeat", 300);
    down("r", 30);
    down("a", 30);
    up("r", 30);
    up("a", 300);
    up("Repeat", 300);

    EXPECT_EQ(chords(), "R Left") << trace();
    EXPECT_EQ(mouse(), "") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// The other key tapped INSIDE the R: Permissive Hold makes R the Num hold.
TEST_F(MouseEntry, a_key_tapped_inside_r_makes_r_the_num_hold) {
    down("Repeat", 300);
    down("r", 30);
    down("a", 30);
    up("a", 30);
    up("r", 300);
    up("Repeat", 300);

    EXPECT_EQ(chords(), "4") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// R first, then the thumb: R is an r, and the thumb a tap of Repeat.
TEST_F(MouseEntry, r_before_the_thumb_is_an_r_and_a_repeat) {
    down("r", 30);
    down("Repeat", 30);
    up("r", 30);
    up("Repeat", 300);

    EXPECT_EQ(text(), "rr") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// A modifier held from before the thumb: Shift, then Nav, then R is a
// capital R. And the Shift that Nav itself has on T, pressed after the thumb,
// is a key that came first.
TEST_F(MouseEntry, r_with_a_modifier_is_that_r) {
    down("t", 300);
    down("Repeat", 300);
    settled("r");
    up("Repeat", 100);
    up("t", 300);

    down("Repeat", 300);
    down("t", 100);
    settled("r");
    up("t", 100);
    up("Repeat", 300);

    for (const char *mod : {"s", "c", "n"}) {
        down(mod, 300);
        down("Repeat", 300);
        settled("r");
        up("Repeat", 100);
        up(mod, 300);
    }

    EXPECT_EQ(chords(), "Shift+R Shift+R Alt+R Ctrl+R Gui+R") << trace();
    expect_no_mouse();
    expect_at_rest();
}

struct Other {
    const char *name;
    const char *hold;  // the key that puts the other layer on, held
};

void PrintTo(const Other &other, std::ostream *os) {
    *os << other.name;
}

const Other others[] = {
    {"sym", "Space"},
    {"num_by_o", "o"},
    {"sys", "Sys"},
    {"sys_by_the_right_key", "SysRight"},
};

class MouseEntryOver : public MouseEntry, public testing::WithParamInterface<Other> {};

// Another layer is on when the thumb goes down. All of them leave the two
// inner thumbs alone, so the thumb is Nav on top of it and R types an r.
TEST_P(MouseEntryOver, with_another_layer_on_r_is_an_r) {
    const Other &other = GetParam();

    down(other.hold, 300);
    down("Repeat", 300);
    EXPECT_TRUE(vib_layer_on("NAV")) << trace();
    settled("r");
    up("Repeat", 100);
    up(other.hold, 300);

    EXPECT_EQ(reports(), "R | -") << trace();
    expect_no_mouse();
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MouseEntryOver, testing::ValuesIn(others), [](const testing::TestParamInfo<Other> &info) { return info.param.name; });

// The Sys lock is another layer too. Locked, the gesture types an r and the
// lock stays; Arcane unlocks as ever.
TEST_F(MouseEntry, with_sys_locked_r_is_an_r) {
    down("Space", 300);
    settled("Arcane");
    up("Space", 300);
    ASSERT_TRUE(vib_layer_on("SYS")) << trace();

    enter();
    EXPECT_EQ(reports(), "R | -") << trace();
    expect_no_mouse();
    EXPECT_TRUE(vib_layer_on("SYS")) << trace();

    settled("Arcane");
    expect_at_rest();
}

// A tapped Lang is waiting for its key when the thumb goes down.
TEST_F(MouseEntry, after_a_tapped_lang_r_is_no_gesture) {
    settled("Lang");
    enter();

    expect_no_mouse();
    EXPECT_EQ(mouse(), "") << trace();
    settled("x");
    expect_at_rest();
}

// The other way round: with Mouse entered this way, the Sys lock cannot be
// made -- it wants no layer on -- and Space with Arcane is what it is.
TEST_F(MouseEntry, in_mouse_by_this_way_the_sys_lock_is_not_made) {
    enter();
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
    down("Space", 300);
    settled("Arcane");
    up("Space", 300);

    EXPECT_FALSE(vib_layer_on("SYS")) << trace();
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();

    mouse_off();
    expect_at_rest();
}

// From QWERTY there is no second way in. Its Nav is held from the left inner
// thumb or the right extra column, and the right inner thumb is Sym: none of
// the pairs opens Mouse, and both Nav routes still navigate.
TEST_F(MouseEntry, qwerty_has_no_second_way_in_and_its_nav_routes_are_as_they_were) {
    vib_default_layer("QWERTY");

    for (const auto &pair : {std::make_pair("Repeat", "r"), std::make_pair("r", "Repeat"), std::make_pair("Tab", "r"), std::make_pair("r", "Tab"), std::make_pair("Tab", "Repeat")}) {
        down(pair.first, 300);
        down(pair.second, 60);
        up(pair.second, 100);
        up(pair.first, 300);
        expect_no_mouse();
    }

    forget();
    under("r", "a");
    under("Tab", "a");
    under("r", "Repeat");  // Alt Repeat: the opposite of the Left
    EXPECT_EQ(chords(), "Left Left Right") << trace();
    expect_at_rest();
}

// With the hands swapped the two thumbs change places. The gesture is
// refused whichever way round it is made.
TEST_F(MouseEntry, with_the_hands_swapped_there_is_no_gesture) {
    vib_swap_hands(true);
    down("r", 300);  // the Nav thumb, by the swap
    ASSERT_TRUE(vib_layer_on("NAV")) << trace();
    settled("Repeat");  // R, by the swap
    up("r", 300);
    expect_no_mouse();

    enter();
    expect_no_mouse();
    vib_swap_hands(false);

    EXPECT_EQ(mouse(), "") << trace();
    expect_at_rest();
}

// The window switcher: Nav, F, and then R. R ends the switcher like any key
// that is not one of its steps, and is an r.
TEST_F(MouseEntry, r_that_ends_the_window_switcher_is_an_r) {
    down("Repeat", 300);
    settled("f");
    settled("r");
    up("Repeat", 300);

    EXPECT_EQ(reports(), "Alt | Alt+Tab | Alt | - | R | -") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// Ordinary R, for the record: tapped it is an r, held it is Num, with Shift
// or Ctrl it is that. None of it has anything to do with Mouse.
TEST_F(MouseEntry, ordinary_r_is_untouched) {
    settled("r");
    under("r", "a");
    under("t", "r");
    under("c", "r");
    type({"a", "r", "e"});
    idle_for(300);

    EXPECT_EQ(chords(), "R 4 Shift+R Ctrl+R A R E") << trace();
    expect_no_mouse();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Repeat, Reverse Repeat and the adaptive keys
// ---------------------------------------------------------------------------

// The swallowed R is no action for Repeat: the x is still what it holds,
// looked at directly with the layer on. It does close Reverse and the
// adaptive context, like the Mouse toggle.
TEST_F(MouseEntry, the_swallowed_r_leaves_repeat_its_memory) {
    settled("x");
    enter();
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();

    EXPECT_EQ(vib_repeat_key(), KC_X) << trace();
    EXPECT_FALSE(vib_reverse_open()) << trace();

    mouse_off();
    expect_at_rest();
}

// A whole visit by this way in, with nothing moved or clicked: Repeat types
// the x again. (This one needs the Repeat commit as well as this one: it is J
// on the way out that would otherwise blank the memory.)
TEST_F(MouseEntry, an_empty_visit_by_this_way_in_leaves_repeat_what_it_had) {
    settled("x");
    enter();
    mouse_off();
    repeat();
    EXPECT_EQ(text(), "xx") << trace();

    // A movement, then the visit: Reverse is closed, Repeat still goes left.
    forget();
    under("Repeat", "a");
    enter();
    mouse_off();
    under("Repeat", "More");
    EXPECT_EQ(chords(), "Left") << trace();
    repeat();
    EXPECT_EQ(chords(), "Left Left") << trace();
    expect_at_rest();
}

// The design's row: out of Mouse, type X, Repeat is xx, and a fresh hold of
// the thumb is Nav.
TEST_F(MouseEntry, after_the_exit_the_thumb_is_repeat_and_nav_again) {
    enter();
    settled(kClick);
    mouse_off();

    forget();
    settled("x");
    repeat();
    under("Repeat", "a");
    EXPECT_EQ(chords(), "X X Left") << trace();
    expect_at_rest();
}

// The adaptive keys: the gesture is a press, and a press closes the context.
TEST_F(MouseEntry, the_gesture_closes_the_adaptive_context) {
    settled("t");
    enter();
    mouse_off();
    settled("Magic");

    EXPECT_EQ(text(), "t") << trace();
    expect_at_rest();
}

}  // namespace
