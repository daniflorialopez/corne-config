// How fast the pointer and the wheel of the Mouse layer go: every mouse
// report QMK sends while a key is held, as numbers, with the millisecond each
// one was sent at.
//
// The numbers are QMK's Mouse Keys in its default "accelerated" mode with
// the settings this keymap builds with. They are QMK's defaults but for the
// pointer's top speed, which config.h has at 8 instead of 10 (MOUSE design
// v1.1, on trial):
//
//   pointer  a step of 8 when the key goes down, the next one 10 ms later,
//            then one every 20 ms, growing over 30 of them to 8 x the top
//            speed: 64 a step, where the default's 10 gave 80
//   wheel    a notch when the key goes down, the next one 10 ms later, then
//            one every 80 ms, growing over 40 of them to 8 notches at a time
//
// The test keyboard scans once a millisecond and QMK waits for MORE than the
// interval, so the gaps measured here are 11, 21 and 81 ms.
//
// A change of speed is a change to the numbers in this file. Nothing here
// knows what a host does with a step: pointer acceleration and the size of a
// scroll notch are the host's.

#include "mouse.hpp"

#include <tuple>

namespace {

class MouseSpeed : public Mouse {
   public:
    // The steps along an axis as runs of the same size: "1x10 2x5 3x5".
    std::string runs(char axis) const {
        std::string out;
        int         size = 0, count = 0;
        auto        flush = [&]() {
            if (count == 0) return;
            if (!out.empty()) out += " ";
            out += std::to_string(size) + "x" + std::to_string(count);
        };
        for (const MouseStep &m : mouse_log) {
            const int step = axis == 'x' ? m.x : axis == 'y' ? m.y : axis == 'v' ? m.v : m.h;
            if (step == 0) continue;
            if (step != size) {
                flush();
                size  = step;
                count = 0;
            }
            count++;
        }
        flush();
        return out;
    }

    // Hold one key for so long, from a standstill, and say how far it went.
    int hold(const char *name, unsigned ms, char axis) {
        forget();
        down(name, ms);
        up(name, 300);
        return travelled(axis);
    }
};

// ---------------------------------------------------------------------------
// The settings
// ---------------------------------------------------------------------------

// What the build was made with. QMK's defaults but for one: the pointer's
// top speed is 8, from config.h, where QMK has 10. The keyboard sets none.
TEST_F(MouseSpeed, the_settings_are_these) {
    EXPECT_EQ(MOUSEKEY_MOVE_DELTA, 8);
    EXPECT_EQ(MOUSEKEY_DELAY, 10);
    EXPECT_EQ(MOUSEKEY_INTERVAL, 20);
    EXPECT_EQ(MOUSEKEY_MAX_SPEED, 8);
    EXPECT_EQ(MOUSEKEY_TIME_TO_MAX, 30);

    EXPECT_EQ(MOUSEKEY_WHEEL_DELTA, 1);
    EXPECT_EQ(MOUSEKEY_WHEEL_DELAY, 10);
    EXPECT_EQ(MOUSEKEY_WHEEL_INTERVAL, 80);
    EXPECT_EQ(MOUSEKEY_WHEEL_MAX_SPEED, 8);
    EXPECT_EQ(MOUSEKEY_WHEEL_TIME_TO_MAX, 40);

    // And they are what QMK is running with, at rest.
    EXPECT_EQ(mk_delay * 10, MOUSEKEY_DELAY);
    EXPECT_EQ(mk_interval, MOUSEKEY_INTERVAL);
    EXPECT_EQ(mk_max_speed, MOUSEKEY_MAX_SPEED);
    EXPECT_EQ(mk_time_to_max, MOUSEKEY_TIME_TO_MAX);
    EXPECT_EQ(mk_wheel_max_speed, MOUSEKEY_WHEEL_MAX_SPEED);
    EXPECT_EQ(mk_wheel_time_to_max, MOUSEKEY_WHEEL_TIME_TO_MAX);
}

// ---------------------------------------------------------------------------
// The pointer
// ---------------------------------------------------------------------------

struct Way {
    const char *name;  // what the key does
    const char *key;   // where it is
    char        axis;
    int         sign;
};

void PrintTo(const Way &way, std::ostream *os) {
    *os << way.name;
}

std::string way_name(const testing::TestParamInfo<Way> &info) {
    return info.param.name;
}

// "8 2 5" with the sign of the direction: "-8 -2 -5".
std::string signed_steps(const std::string &steps, int sign) {
    if (sign > 0) return steps;
    std::string out = "-";
    for (char c : steps) {
        out += c;
        if (c == ' ') out += '-';
    }
    return out;
}

const Way pointer_ways[] = {
    {"left", kLeft, 'x', -1},
    {"right", kRight, 'x', +1},
    {"up", kUp, 'y', -1},
    {"down", kDown, 'y', +1},
};

class MousePointer : public MouseSpeed, public testing::WithParamInterface<Way> {};

// One second of a direction held from a standstill, the same in all four:
// the first step at once, the ramp, the top speed, and nothing along the
// other axis or on the wheel.
TEST_P(MousePointer, ramps_from_the_first_step_to_the_top_speed) {
    const Way &way = GetParam();

    mouse_on();
    down(way.key, 1000);
    up(way.key, 300);

    EXPECT_EQ(steps(way.axis), signed_steps("8 2 4 6 8 10 12 14 17 19 21 23 25 27 29 32 34 36 38 40 42 44 46 49 51 53 55 57 59 61"
                                            " 64 64 64 64 64 64 64 64 64 64 64 64 64 64 64 64 64 64 64",
                                            way.sign))
        << trace();
    EXPECT_EQ(gaps(way.axis), "11 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21"
                              " 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21 21")
        << trace();
    EXPECT_EQ(travelled(way.axis), way.sign * 2138) << trace();

    // The ramp as mouse.hpp works it out from the settings, for the tests
    // that only need "the ordinary speed": the same numbers.
    EXPECT_EQ(steps(way.axis), signed_steps(ordinary_steps(0, 49), way.sign)) << trace();

    EXPECT_EQ(steps(way.axis == 'x' ? 'y' : 'x'), "") << trace();
    EXPECT_EQ(steps('v'), "") << trace();
    EXPECT_EQ(steps('h'), "") << trace();
    expect_still();

    mouse_off();
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MousePointer, testing::ValuesIn(pointer_ways), way_name);

// How far a hold of a given length goes. The first rows are the short
// corrections, the last ones the long crossings. With QMK's top speed of 10
// the same rows were 8, 15, 46, 212, 800, 2678 and 6438.
TEST_F(MouseSpeed, how_far_the_pointer_goes_for_how_long_a_hold) {
    mouse_on();

    EXPECT_EQ(hold(kRight, 5, 'x'), 8) << trace();
    EXPECT_EQ(hold(kRight, 40, 'x'), 14) << trace();
    EXPECT_EQ(hold(kRight, 100, 'x'), 38) << trace();
    EXPECT_EQ(hold(kRight, 250, 'x'), 169) << trace();
    EXPECT_EQ(hold(kRight, 500, 'x'), 637) << trace();
    EXPECT_EQ(hold(kRight, 1000, 'x'), 2138) << trace();
    EXPECT_EQ(hold(kRight, 2000, 'x'), 5146) << trace();

    mouse_off();
    expect_at_rest();
}

// The top speed is reached with the thirty-first report, 620 ms after the
// key went down.
TEST_F(MouseSpeed, the_pointer_is_at_its_top_speed_after_this_long) {
    mouse_on();
    down(kRight, 1000);
    up(kRight, 300);

    size_t   index = 0;
    uint32_t start = 0, top = 0;
    for (const MouseStep &m : mouse_log) {
        if (m.x == 0) continue;
        if (index == 0) start = m.at;
        index++;
        if (m.x == 64) {
            top = m.at;
            break;
        }
    }
    EXPECT_EQ(index, 31u) << trace();
    EXPECT_EQ(top - start, 620u) << trace();

    mouse_off();
    expect_at_rest();
}

// Letting go stops it at once, and the next press starts from the first step
// again: the ramp is not carried over.
TEST_F(MouseSpeed, the_pointer_stops_on_release_and_the_ramp_starts_again) {
    mouse_on();
    down(kRight, 400);
    up(kRight, 1);
    expect_still();

    forget();
    down(kRight, 60);
    up(kRight, 300);
    EXPECT_EQ(steps('x'), "8 2 4 6") << trace();

    mouse_off();
    expect_at_rest();
}

// Two directions at once: each axis gets the step divided by the square root
// of two, so the diagonal is no faster than a straight line. The second key
// does not start the ramp again: 15 is the 21 the ramp had reached, shared.
//
// The one report that is not shared is the one the second key sends as it
// goes down. It carries the speed reached so far along the new axis, 19, and
// along the old one that key's first step again, 8.
TEST_F(MouseSpeed, a_diagonal_shares_the_step_between_the_axes) {
    mouse_on();
    down(kRight, 200);
    forget();
    down(kDown, 200);

    EXPECT_EQ(steps('x'), "8 15 16 18 19 21 23 24 25 27") << trace();
    EXPECT_EQ(steps('y'), "19 15 16 18 19 21 23 24 25 27") << trace();

    // One of the two let go: the other carries on up the same ramp.
    up(kDown, 1);
    forget();
    idle_for(60);
    EXPECT_EQ(steps('y'), "") << trace();
    EXPECT_EQ(steps('x'), "40 42") << trace();

    up(kRight, 300);
    expect_still();
    mouse_off();
    expect_at_rest();
}

// A QMK habit worth knowing for drags: a button pressed or let go while a
// direction is held sends one report of its own, and that report carries the
// direction's FIRST step again, whatever the speed has grown to.
TEST_F(MouseSpeed, a_button_during_a_movement_repeats_the_first_step) {
    mouse_on();
    down(kRight, 200);
    forget();
    down(kClick, 1);
    EXPECT_EQ(steps('x'), "8") << trace();
    EXPECT_EQ(buttons(), "Button1") << trace();

    forget();
    up(kClick, 1);
    EXPECT_EQ(steps('x'), "8") << trace();

    up(kRight, 300);
    expect_still();
    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// The wheel
// ---------------------------------------------------------------------------

const Way wheel_ways[] = {
    {"up", kWheelUp, 'v', +1},
    {"down", kWheelDown, 'v', -1},
    {"left", kWheelLeft, 'h', -1},
    {"right", kWheelRight, 'h', +1},
};

class MouseWheel : public MouseSpeed, public testing::WithParamInterface<Way> {};

// Four seconds of a scroll held from a standstill, the same in all four
// directions: one notch at a time for the first three quarters of a second,
// then two, three ... up to eight at a time after 3.2 seconds.
TEST_P(MouseWheel, ramps_from_one_notch_to_eight) {
    const Way &way = GetParam();

    mouse_on();
    down(way.key, 4000);
    up(way.key, 300);

    const std::string s = way.sign > 0 ? "" : "-";
    EXPECT_EQ(runs(way.axis), s + "1x10 " + s + "2x5 " + s + "3x5 " + s + "4x5 " + s + "5x5 " + s + "6x5 " + s + "7x5 " + s + "8x11") << trace();
    EXPECT_EQ(gaps(way.axis).substr(0, 20), "11 81 81 81 81 81 81") << trace();
    EXPECT_EQ(travelled(way.axis), way.sign * 233) << trace();

    EXPECT_EQ(steps(way.axis == 'v' ? 'h' : 'v'), "") << trace();
    EXPECT_EQ(steps('x'), "") << trace();
    EXPECT_EQ(steps('y'), "") << trace();
    expect_still();

    mouse_off();
    expect_at_rest();
}

INSTANTIATE_TEST_SUITE_P(Each, MouseWheel, testing::ValuesIn(wheel_ways), way_name);

// How many notches a scroll of a given length makes.
TEST_F(MouseSpeed, how_far_the_wheel_goes_for_how_long_a_hold) {
    mouse_on();

    EXPECT_EQ(hold(kWheelDown, 40, 'v'), -2) << trace();
    EXPECT_EQ(hold(kWheelDown, 250, 'v'), -4) << trace();
    EXPECT_EQ(hold(kWheelDown, 500, 'v'), -8) << trace();
    EXPECT_EQ(hold(kWheelDown, 1000, 'v'), -18) << trace();
    EXPECT_EQ(hold(kWheelDown, 2000, 'v'), -60) << trace();

    mouse_off();
    expect_at_rest();
}

// The wheel keeps its own count: moving the pointer for a while first does
// not make the scroll that follows any faster.
TEST_F(MouseSpeed, the_wheel_ramp_does_not_depend_on_the_pointer) {
    mouse_on();
    down(kRight, 1000);
    forget();
    down(kWheelDown, 500);
    up(kWheelDown, 1);

    EXPECT_EQ(runs('v'), "-1x8") << trace();

    up(kRight, 300);
    expect_still();
    mouse_off();
    expect_at_rest();
}

}  // namespace
