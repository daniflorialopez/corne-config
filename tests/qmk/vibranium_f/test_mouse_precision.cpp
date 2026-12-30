// The precision thumb of the Mouse layer: the right inner thumb, held, makes
// the pointer and the wheel move by the smallest step. MOUSE design v1.1 of
// 29 December 2026.
//
//   - the thumb itself: a tap sends nothing and repeats nothing, a hold opens
//     no layer; on QWERTY it covers the Sym hold and Alt Repeat; what was on
//     the thumb is back when the layer is left;
//   - the speed with it held, report by report, on both axes of the pointer
//     and both of the wheel -- and that the speed with it UP is what it was;
//   - changing speed during a movement, both ways;
//   - a drag with it: every direction, every order of letting go;
//   - leaving the layer with it still down.
//
// test_mouse_speed.cpp has the ordinary speed and is not changed by any of
// this: that is the point of how the thumb is made (see MS_ACL0 in keymap.c).

#include "mouse.hpp"

#include <algorithm>
#include <tuple>

namespace {

class MousePrecise : public Mouse {
   public:
    // Every step along an axis has this size; how many there were.
    int count_all(char axis, int size) {
        int count = 0;
        for (const MouseStep &m : mouse_log) {
            const int step = axis == 'x' ? m.x : axis == 'y' ? m.y : axis == 'v' ? m.v : m.h;
            if (step == 0) continue;
            EXPECT_EQ(step, size) << "a step along " << axis << " at " << m.at << " ms\n";
            count++;
        }
        return count;
    }

    // The thumb is up and QMK has its ordinary speeds back.
    void expect_ordinary_speed() {
        EXPECT_EQ(mk_max_speed, MOUSEKEY_MAX_SPEED) << trace();
        EXPECT_EQ(mk_wheel_max_speed, MOUSEKEY_WHEEL_MAX_SPEED) << trace();
    }
};

// ---------------------------------------------------------------------------
// The thumb itself
// ---------------------------------------------------------------------------

// A tap of it is nothing: no text, no Repeat of the x from before, no layer,
// and no mouse report either.
TEST_F(MousePrecise, a_tap_of_the_thumb_sends_nothing_at_all) {
    settled("x");
    mouse_on();
    settled(kPrecise);
    settled(kPrecise);

    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    EXPECT_TRUE(mouse_log.empty()) << trace();
    EXPECT_EQ(text(), "x") << trace();
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();

    mouse_off();
    expect_at_rest();
}

// Held, it is not the Nav hold: X under it is an x, not Cut. And it is still
// held after any length of time: no timer turns it into something else.
TEST_F(MousePrecise, held_it_opens_no_layer) {
    mouse_on();
    down(kPrecise, 300);
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();
    settled("x");
    idle_for(3000);
    EXPECT_EQ(mk_max_speed, 0) << trace();
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();
    up(kPrecise, 300);

    EXPECT_EQ(reports(), "X | -") << trace();
    EXPECT_TRUE(mouse_log.empty()) << trace();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

// The same position on QWERTY is the Fn hold (QWERTY v2; the Sym hold until
// then). With Mouse on it is the precision thumb there too: the Q beneath X
// stays a q.
TEST_F(MousePrecise, on_qwerty_it_covers_the_fn_hold) {
    vib_default_layer("QWERTY");
    mouse_on();
    down(kPrecise, 300);
    EXPECT_FALSE(vib_layer_on("QFN")) << trace();
    EXPECT_EQ(mk_max_speed, 0) << trace();
    settled("x");
    up(kPrecise, 300);

    EXPECT_EQ(reports(), "Q | -") << trace();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

// With Nav held on QWERTY the position is Alt Repeat: after a Left it sends
// a Right. With Mouse on it is the precision thumb there as well, it sends
// nothing -- and it does not disturb what Alt Repeat remembers: out of Mouse
// again, Alt Repeat still answers the Left.
TEST_F(MousePrecise, on_qwerty_it_covers_alt_repeat_and_leaves_its_memory_alone) {
    vib_default_layer("QWERTY");
    under("r", "a");  // Nav + the Left of the Nav layer
    ASSERT_EQ(chords(), "Left") << trace();

    mouse_on();
    down("r", 300);
    ASSERT_TRUE(vib_layer_on("NAV")) << trace();
    settled(kPrecise);
    up("r", 300);
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    mouse_off();

    forget();
    under("r", kPrecise);
    EXPECT_EQ(chords(), "Right") << trace();
    expect_at_rest();
}

// What was on the thumb is back when the layer is left: Repeat on a tap and
// Nav on a hold, and on QWERTY the Fn hold.
TEST_F(MousePrecise, what_was_on_the_thumb_is_back_after_the_exit) {
    mouse_on();
    settled(kPrecise);
    mouse_off();

    settled("x");
    repeat();
    under("Repeat", "a");
    EXPECT_EQ(chords(), "X X Left") << trace();

    vib_default_layer("QWERTY");
    mouse_on();
    settled(kPrecise);
    mouse_off();
    forget();
    under("Repeat", "x");  // Fn + the 1 on Q
    EXPECT_EQ(chords(), "1") << trace();
    expect_at_rest();
}

// A thumb that was holding Nav when the layer came on is still holding Nav:
// the speed is ordinary, and letting it go ends Nav and sends nothing. Only a
// fresh press is the precision thumb.
TEST_F(MousePrecise, a_thumb_held_from_before_the_layer_is_still_the_nav_hold) {
    down("Repeat", 300);
    ASSERT_TRUE(vib_layer_on("NAV")) << trace();
    under("Sys", "j");
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
    forget();

    expect_ordinary_speed();
    down(kRight, 60);
    up(kRight, 100);
    EXPECT_EQ(steps('x'), ordinary_steps(0, 4)) << trace();

    up("Repeat", 300);
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();
    EXPECT_EQ(reports(), "") << trace();

    forget();
    down(kPrecise, 100);
    down(kRight, 60);
    up(kRight, 100);
    up(kPrecise, 300);
    EXPECT_EQ(steps('x'), "1 1 1 1") << trace();

    mouse_off();
    expect_at_rest();
}

// With a Sys key held over Mouse the thumb is still the precision thumb: Sys
// has nothing on the thumbs, and Mouse lies above it.
TEST_F(MousePrecise, it_is_the_precision_thumb_under_a_sys_key_too) {
    mouse_on();
    for (const char *hold : {"Sys", "SysRight"}) {
        forget();
        down(hold, 300);
        down(kPrecise, 100);
        down(kRight, 60);
        up(kRight, 100);
        up(kPrecise, 100);
        up(hold, 300);
        EXPECT_EQ(steps('x'), "1 1 1 1") << hold << "\n" << trace();
        EXPECT_EQ(reports(), "") << hold << "\n" << trace();
        EXPECT_EQ(extras(), "") << hold << "\n" << trace();
    }

    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// The speed with the thumb held
// ---------------------------------------------------------------------------

struct Way {
    const char *name;
    const char *key;
    char        axis;
    int         sign;
};

void PrintTo(const Way &way, std::ostream *os) {
    *os << way.name;
}

std::string way_name(const testing::TestParamInfo<Way> &info) {
    return info.param.name;
}

const Way pointer_ways[] = {
    {"left", kLeft, 'x', -1},
    {"right", kRight, 'x', +1},
    {"up", kUp, 'y', -1},
    {"down", kDown, 'y', +1},
};

class MousePrecisePointer : public MousePrecise, public testing::WithParamInterface<Way> {};

// One second of a direction with the thumb held: a step of 1 when the key
// goes down, the next 10 ms later, then one every 20 ms, and it never grows.
// Forty-nine steps of 1, where the ordinary speed is in the thousands by then
// (test_mouse_speed.cpp).
TEST_P(MousePrecisePointer, moves_by_one_and_never_faster) {
    const Way &way = GetParam();

    mouse_on();
    down(kPrecise, 100);
    down(way.key, 1000);
    up(way.key, 300);
    up(kPrecise, 300);

    EXPECT_EQ(count_all(way.axis, way.sign), 49) << trace();
    EXPECT_EQ(gaps(way.axis).substr(0, 20), "11 21 21 21 21 21 21") << trace();
    EXPECT_EQ(travelled(way.axis), way.sign * 49) << trace();
    EXPECT_EQ(steps(way.axis == 'x' ? 'y' : 'x'), "") << trace();
    EXPECT_EQ(steps('v'), "") << trace();
    EXPECT_EQ(steps('h'), "") << trace();
    expect_still();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MousePrecisePointer, testing::ValuesIn(pointer_ways), way_name);

const Way wheel_ways[] = {
    {"up", kWheelUp, 'v', +1},
    {"down", kWheelDown, 'v', -1},
    {"left", kWheelLeft, 'h', -1},
    {"right", kWheelRight, 'h', +1},
};

class MousePreciseWheel : public MousePrecise, public testing::WithParamInterface<Way> {};

// Four seconds of a scroll with the thumb held: one notch when the key goes
// down, the next 10 ms later, then one every 80 ms, and never more than one.
// Fifty-one notches where the ordinary scroll has made 233.
TEST_P(MousePreciseWheel, turns_by_one_notch_and_never_faster) {
    const Way &way = GetParam();

    mouse_on();
    down(kPrecise, 100);
    down(way.key, 4000);
    up(way.key, 300);
    up(kPrecise, 300);

    EXPECT_EQ(count_all(way.axis, way.sign), 51) << trace();
    EXPECT_EQ(gaps(way.axis).substr(0, 20), "11 81 81 81 81 81 81") << trace();
    EXPECT_EQ(steps(way.axis == 'v' ? 'h' : 'v'), "") << trace();
    EXPECT_EQ(steps('x'), "") << trace();
    EXPECT_EQ(steps('y'), "") << trace();
    expect_still();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MousePreciseWheel, testing::ValuesIn(wheel_ways), way_name);

// How far a tap and a hold of a direction go with the thumb held. The same
// holds at the ordinary speed are in test_mouse_speed.cpp.
TEST_F(MousePrecise, how_far_the_pointer_goes_for_how_long_a_hold) {
    mouse_on();
    down(kPrecise, 100);
    for (const auto &row : {std::make_pair(5u, 1), std::make_pair(40u, 3), std::make_pair(250u, 13), std::make_pair(1000u, 49)}) {
        forget();
        down(kRight, row.first);
        up(kRight, 300);
        EXPECT_EQ(travelled('x'), row.second) << row.first << " ms\n" << trace();
    }
    up(kPrecise, 300);

    mouse_off();
    expect_at_rest();
}

// A diagonal with the thumb held is one step along each axis.
TEST_F(MousePrecise, a_diagonal_is_one_along_each_axis) {
    mouse_on();
    down(kPrecise, 100);
    down(kRight, 20);
    down(kDown, 200);
    up(kRight, 20);
    up(kDown, 100);
    up(kPrecise, 300);

    EXPECT_GT(count_all('x', 1), 5) << trace();
    EXPECT_GT(count_all('y', 1), 5) << trace();

    mouse_off();
    expect_at_rest();
}

// With the thumb up again the ordinary speed is back at once: the first step
// of 8, and the ramp.
TEST_F(MousePrecise, the_ordinary_speed_is_back_when_the_thumb_is_up) {
    mouse_on();
    down(kPrecise, 100);
    down(kRight, 300);
    up(kRight, 100);
    down(kWheelDown, 300);
    up(kWheelDown, 100);
    up(kPrecise, 300);
    expect_ordinary_speed();

    forget();
    down(kRight, 100);
    up(kRight, 300);
    EXPECT_EQ(steps('x'), ordinary_steps(0, 6)) << trace();

    forget();
    down(kWheelDown, 1000);
    up(kWheelDown, 300);
    EXPECT_EQ(travelled('v'), -18) << trace();

    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Changing speed during a movement
// ---------------------------------------------------------------------------

// A direction is held at the ordinary speed and the thumb goes down. The
// thumb sends no report of its own -- QMK's stock key would repeat the
// direction's first step, 8, at that moment -- and every step after it is 1.
TEST_F(MousePrecise, the_thumb_going_down_slows_a_movement_without_a_jump) {
    mouse_on();
    down(kRight, 190);
    EXPECT_EQ(steps('x'), ordinary_steps(0, 10)) << trace();

    forget();
    down(kPrecise, 5);
    EXPECT_EQ(steps('x'), "") << "the thumb sent a step of its own\n" << trace();
    idle_for(200);
    EXPECT_GT(count_all('x', 1), 8) << trace();

    up(kRight, 100);
    up(kPrecise, 300);
    expect_still();

    mouse_off();
    expect_at_rest();
}

// The other way: the thumb comes up while the direction is still held. Again
// no report of its own. The ordinary speed does not start over: QMK has gone
// on counting underneath, so the pointer is at once as fast as if the thumb
// had never been down -- here, after 400 ms, at step twenty of the ramp.
TEST_F(MousePrecise, the_thumb_coming_up_resumes_the_ramp_where_it_would_be) {
    mouse_on();
    down(kPrecise, 100);
    down(kRight, 400);
    EXPECT_EQ(count_all('x', 1), 20) << trace();

    forget();
    up(kPrecise, 5);
    EXPECT_EQ(steps('x'), "") << "the thumb sent a step of its own\n" << trace();
    idle_for(80);
    EXPECT_EQ(steps('x'), ordinary_steps(20, 4)) << trace();

    up(kRight, 300);
    expect_still();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

// The wheel, both ways: a scroll that has grown to two notches drops to one
// when the thumb goes down, and is back on its ramp when it comes up -- where
// the ramp would be by then, four notches.
TEST_F(MousePrecise, the_wheel_changes_speed_during_a_scroll_as_well) {
    mouse_on();
    down(kWheelDown, 1000);
    EXPECT_EQ(steps('v').substr(steps('v').size() - 5), "-2 -2") << trace();

    forget();
    down(kPrecise, 500);
    EXPECT_EQ(count_all('v', -1), 6) << trace();

    forget();
    up(kPrecise, 300);
    EXPECT_EQ(count_all('v', -4), 4) << trace();

    up(kWheelDown, 300);
    expect_still();

    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// A drag with the thumb held
// ---------------------------------------------------------------------------

// The check of the design note: precision held, H held, and movement in all
// eight directions. Every step is 1 and the button is down throughout.
TEST_F(MousePrecise, a_precise_drag_reaches_all_eight_directions) {
    mouse_on();
    down(kPrecise, 100);
    down(kDrag, 100);

    const std::pair<const char *, const char *> ways[] = {
        {kRight, nullptr}, {kRight, kDown}, {kDown, nullptr}, {kDown, kLeft}, {kLeft, nullptr}, {kLeft, kUp}, {kUp, nullptr}, {kUp, kRight},
    };
    for (const auto &way : ways) {
        down(way.first, 20);
        if (way.second) down(way.second, 20);
        idle_for(150);
        EXPECT_NE(last_mouse().find("Button1"), std::string::npos) << way.first << "\n" << trace();
        up(way.first, 20);
        if (way.second) up(way.second, 20);
        expect_still(100);
    }
    for (const MouseStep &m : mouse_log) {
        EXPECT_LE(std::abs(m.x), 1) << "at " << m.at << " ms\n";
        EXPECT_LE(std::abs(m.y), 1) << "at " << m.at << " ms\n";
    }
    up(kDrag, 100);
    up(kPrecise, 300);

    EXPECT_EQ(buttons(), "Button1 | -") << trace();
    EXPECT_EQ(mouse(), "Button1 Right Down Left Up") << trace();
    EXPECT_EQ(reports(), "") << trace();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

class MousePreciseRelease : public MousePrecise, public testing::WithParamInterface<const char *> {};

// The three that are down -- the movement (m), H (h) and the thumb (p) -- let
// go in every order. The button comes up once, when H does. The movement
// stops when its key does. Nothing is left: no speed, no button, no motion.
TEST_P(MousePreciseRelease, in_any_order_leaves_nothing_behind) {
    const std::string order = GetParam();

    mouse_on();
    down(kPrecise, 100);
    down(kDrag, 100);
    down(kRight, 200);

    for (char which : order) {
        switch (which) {
            case 'm':
                up(kRight, 1);
                expect_still(100);
                break;
            case 'h':
                EXPECT_NE(last_mouse().find("Button1"), std::string::npos) << "the button was dropped early\n" << trace();
                up(kDrag, 100);
                EXPECT_EQ(last_mouse().find("Button1"), std::string::npos) << trace();
                break;
            case 'p':
                up(kPrecise, 100);
                expect_ordinary_speed();
                break;
        }
    }
    idle_for(300);

    EXPECT_EQ(buttons(), "Button1 | -") << trace();
    EXPECT_EQ(reports(), "") << trace();
    expect_still();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MousePreciseRelease, testing::Values("mhp", "mph", "hmp", "hpm", "pmh", "phm"));

// Changing speed never drops a drag: H held and a direction held, the thumb
// down and up three times. The button is reported down the whole time.
TEST_F(MousePrecise, changing_speed_never_drops_the_drag) {
    mouse_on();
    down(kDrag, 100);
    down(kRight, 100);
    for (int i = 0; i < 3; i++) {
        down(kPrecise, 120);
        up(kPrecise, 120);
    }
    for (const MouseStep &m : mouse_log) {
        EXPECT_EQ(m.buttons, 1u) << "at " << m.at << " ms\n";
    }
    up(kRight, 50);
    up(kDrag, 300);

    EXPECT_EQ(buttons(), "Button1 | -") << trace();
    expect_still();
    expect_ordinary_speed();

    mouse_off();
    expect_at_rest();
}

// QMK's habit with buttons (test_mouse_speed.cpp), seen from here: a button
// pressed or let go while a direction is held repeats that direction's first
// step. A direction that went down with the thumb held has a first step of
// 1. One that was already down when the thumb arrived keeps its 8, so a
// click in the middle of THAT movement moves the pointer by 8.
TEST_F(MousePrecise, a_button_during_a_precise_movement_repeats_its_first_step) {
    mouse_on();
    down(kPrecise, 100);
    down(kRight, 100);
    forget();
    down(kClick, 1);
    up(kClick, 1);
    EXPECT_EQ(steps('x'), "1 1") << trace();
    up(kRight, 100);
    up(kPrecise, 300);

    down(kRight, 100);
    down(kPrecise, 100);
    forget();
    down(kClick, 1);
    up(kClick, 1);
    EXPECT_EQ(steps('x'), "8 8") << trace();
    up(kRight, 100);
    up(kPrecise, 300);

    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Leaving the layer with the thumb down
// ---------------------------------------------------------------------------

// J with the thumb held. The layer goes; the thumb is still the precision
// thumb until it comes up -- QMK remembers what it was pressed as -- and then
// it is just let go: no Nav, no Repeat, no F24, no Alt. After that the thumb
// is Repeat again, and a fresh hold of it is Nav.
TEST_F(MousePrecise, leaving_with_the_thumb_down_leaves_nothing_behind) {
    mouse_on();
    down(kPrecise, 300);
    settled("j");
    ASSERT_FALSE(vib_layer_on("MOUSE")) << trace();
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();

    up(kPrecise, 300);
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();
    expect_ordinary_speed();

    settled("x");
    repeat();
    EXPECT_EQ(text(), "xx") << trace();

    forget();
    down("Repeat", 300);
    EXPECT_TRUE(vib_layer_on("NAV")) << trace();
    settled("a");
    up("Repeat", 300);
    EXPECT_EQ(chords(), "Left") << trace();
    expect_at_rest();
}

class MousePreciseExit : public MousePrecise, public testing::WithParamInterface<bool> {};

// The same with H held as well, the thumb and H let go in either order after
// the exit. The button comes up once, with H; H types nothing and is no Alt.
TEST_P(MousePreciseExit, with_h_held_as_well_the_button_comes_up_with_h) {
    const bool thumb_first = GetParam();

    mouse_on();
    down(kPrecise, 100);
    down(kDrag, 300);
    settled("j");
    ASSERT_FALSE(vib_layer_on("MOUSE")) << trace();
    EXPECT_EQ(last_mouse(), "Button1") << "the button was dropped at the exit\n" << trace();

    if (thumb_first) {
        up(kPrecise, 300);
        EXPECT_EQ(last_mouse(), "Button1") << trace();
        up(kDrag, 300);
    } else {
        up(kDrag, 300);
        EXPECT_EQ(last_mouse(), "-") << trace();
        up(kPrecise, 300);
    }

    EXPECT_EQ(buttons(), "Button1 | -") << trace();
    EXPECT_EQ(reports(), "") << trace();
    EXPECT_FALSE(vib_layer_on("NAV")) << trace();
    expect_still();
    expect_ordinary_speed();
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MousePreciseExit, testing::Bool(), [](const testing::TestParamInfo<bool> &info) { return info.param ? "thumb_let_go_first" : "h_let_go_first"; });

// Back in the layer after such an exit, the speed is the ordinary one.
TEST_F(MousePrecise, the_speed_is_ordinary_on_coming_back) {
    mouse_on();
    down(kPrecise, 100);
    down(kRight, 200);
    settled("j");
    up(kRight, 50);
    up(kPrecise, 300);

    mouse_on();
    down(kRight, 100);
    up(kRight, 300);
    EXPECT_EQ(steps('x'), ordinary_steps(0, 6)) << trace();

    mouse_off();
    expect_at_rest();
}

}  // namespace
