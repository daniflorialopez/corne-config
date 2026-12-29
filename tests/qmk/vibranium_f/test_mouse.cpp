// Event-level tests for the Mouse layer, written for the MOUSE design v1.1 of
// 29 December 2026.
//
//   - every position of the layer from both default layers: the ones that
//     move the pointer, scroll or click, and that every other position does
//     exactly what it does without the layer;
//   - in by Sys + J and out by J, from Vibranium and from QWERTY;
//   - release on key-up: a button, a movement or a scroll that is still held
//     when the layer is left ends when its own key comes up, once, and types
//     nothing;
//   - buttons, alone, together and with a modifier of the left hand; two
//     directions at once; the chords with the layer on;
//   - the left button on its two keys, U to click and H to hold: a drag from
//     H in all eight directions, and what the two do when they overlap.
//
// How fast the pointer and the wheel go is in test_mouse_speed.cpp. Mouse
// with a Sys key held over it, and Mouse against the Sys lock, are in
// test_sys.cpp and test_sys_lock.cpp.
//
// Positions are pressed by what they do (kRight, kClick): mouse.hpp has the
// layout. Keys carry their base-layer names whatever layer is active, also
// in QWERTY.
//
// Still synthetic: no keyboard, no host, no pointer on a screen.

#include "mouse.hpp"

#include <tuple>

namespace {

// ---------------------------------------------------------------------------
// The layout
// ---------------------------------------------------------------------------

class MousePlace : public Mouse, public testing::WithParamInterface<std::tuple<Place, const char *>> {};

// A position of the layer does its one thing for as long as it is down, from
// either default layer, and nothing else reaches the host: no letter from the
// layer beneath, no key, no media key.
TEST_P(MousePlace, does_its_one_thing_and_nothing_else) {
    const Place &place = std::get<0>(GetParam());
    vib_default_layer(std::get<1>(GetParam()));

    mouse_on();
    down(place.name, 200);
    up(place.name, 300);

    EXPECT_EQ(mouse(), place.does) << trace();
    EXPECT_EQ(last_mouse(), "-") << trace();
    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_still();

    mouse_off();
    expect_at_rest();
}

std::string place_name(const testing::TestParamInfo<std::tuple<Place, const char *>> &info) {
    return std::string(std::get<0>(info.param).name) + "_on_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, MousePlace, testing::Combine(testing::ValuesIn(assigned_places()), testing::ValuesIn(defaults)), place_name);

class MouseOpen : public Mouse, public testing::WithParamInterface<std::tuple<const char *, const char *>> {
   public:
    // What a key does: tapped and followed by a letter, then held with a
    // letter inside it. Everything that reaches the host, as one string.
    std::string probe(const std::string &name) {
        const char *letter = name == "x" ? "w" : "x";
        settled("b");  // something for Repeat to hold, the same in both runs
        forget();

        settled(name);
        settled(letter);
        settled("Space");

        down(name, 300);
        settled(letter);
        up(name, 300);
        settled("Space");
        return sent();
    }
};

// Every position the layer leaves open does exactly what it does without the
// layer, tapped and held: the left hand with its home-row modifiers, the
// extra columns, the thumbs.
TEST_P(MouseOpen, does_what_it_does_without_the_layer) {
    const std::string name = std::get<0>(GetParam());
    vib_default_layer(std::get<1>(GetParam()));

    const std::string plain = probe(name);
    ASSERT_NE(plain, "keys[] consumer[] mouse[]") << "the probe sent nothing at all\n" << trace();

    mouse_on();
    const std::string covered = probe(name);
    EXPECT_TRUE(vib_layer_on("MOUSE")) << "the key left the layer\n" << trace();
    mouse_off();

    EXPECT_EQ(covered, plain);
    expect_at_rest();
}

std::string open_name(const testing::TestParamInfo<std::tuple<const char *, const char *>> &info) {
    return std::string(std::get<0>(info.param)) + "_on_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, MouseOpen, testing::Combine(testing::ValuesIn(open_positions()), testing::ValuesIn(defaults)), open_name);

// The count of the design note, taken from the layer itself: so many
// positions assigned, the rest of the forty transparent.
TEST_F(Mouse, the_layer_assigns_this_many_positions) {
    EXPECT_EQ(vib_keys_on("MOUSE"), kAssigned);
    EXPECT_EQ(static_cast<int>(assigned_places().size()) + 1, kAssigned) << "mouse.hpp and the layer disagree";
    EXPECT_EQ(static_cast<int>(open_positions().size()), 40 - kAssigned) << "mouse.hpp and the layer disagree";
}

// ---------------------------------------------------------------------------
// In and out
// ---------------------------------------------------------------------------

// Either Sys key with J opens the layer, when J is let go; J alone closes it.
// The same from QWERTY, where the three keys are in the same places.
TEST_F(Mouse, sys_j_opens_it_and_j_closes_it_from_both_default_layers) {
    for (const char *layer : defaults) {
        vib_default_layer(layer);
        for (const char *hold : {"Sys", "SysRight"}) {
            down(hold, 300);
            down("j", 60);
            EXPECT_FALSE(vib_layer_on("MOUSE")) << layer << " " << hold << ": on the press already\n" << trace();
            up("j", 300);
            EXPECT_TRUE(vib_layer_on("MOUSE")) << layer << " " << hold << "\n" << trace();
            up(hold, 300);
            EXPECT_TRUE(vib_layer_on("MOUSE")) << layer << " " << hold << "\n" << trace();

            settled("j");
            EXPECT_FALSE(vib_layer_on("MOUSE")) << layer << " " << hold << "\n" << trace();
        }
    }

    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Release on key-up
// ---------------------------------------------------------------------------

class MouseButton : public Mouse, public testing::WithParamInterface<Place> {};

// The observation of the design note, on the keyboard: hold a button, move,
// let the movement go, leave with J. The button stays down until its own key
// comes up, and then it is released once. Nothing is typed by the key that
// held it, although the layer it was pressed on has gone.
TEST_P(MouseButton, held_across_the_exit_is_released_by_its_own_key) {
    const Place &button = GetParam();

    mouse_on();
    down(button.name, 200);
    down(kRight, 300);
    up(kRight, 100);
    settled("j");

    EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
    EXPECT_EQ(last_mouse(), button.does) << "the button was dropped at the exit\n" << trace();
    expect_still();

    up(button.name, 300);

    EXPECT_EQ(buttons(), std::string(button.does) + " | -") << trace();
    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_still();
    expect_at_rest();
}

std::vector<Place> button_places() {
    std::vector<Place> out;
    for (const Place &place : places) {
        if (std::string(place.does).rfind("Button", 0) == 0) out.push_back(place);
    }
    return out;
}

std::string button_name(const testing::TestParamInfo<Place> &info) {
    return info.param.name;
}

INSTANTIATE_TEST_SUITE_P(Each, MouseButton, testing::ValuesIn(button_places()), button_name);

// A direction still held when the layer is left keeps the pointer going --
// QMK remembers what the key was pressed as -- and stops it when the key
// comes up. Its letter is not typed.
TEST_F(Mouse, a_movement_held_across_the_exit_stops_when_its_key_comes_up) {
    mouse_on();
    down(kRight, 200);
    settled("j");
    ASSERT_FALSE(vib_layer_on("MOUSE")) << trace();

    const size_t before = mouse_log.size();
    idle_for(200);
    EXPECT_GT(mouse_log.size(), before) << "the pointer stopped at the exit, with the key still down\n" << trace();

    up(kRight, 1);
    expect_still();

    EXPECT_EQ(mouse(), "Right") << trace();
    EXPECT_EQ(reports(), "") << trace();
    expect_at_rest();
}

TEST_F(Mouse, a_scroll_held_across_the_exit_stops_when_its_key_comes_up) {
    mouse_on();
    down(kWheelDown, 200);
    settled("j");
    ASSERT_FALSE(vib_layer_on("MOUSE")) << trace();

    const size_t before = mouse_log.size();
    idle_for(400);
    EXPECT_GT(mouse_log.size(), before) << "the wheel stopped at the exit, with the key still down\n" << trace();

    up(kWheelDown, 1);
    expect_still();

    EXPECT_EQ(mouse(), "WheelDown") << trace();
    EXPECT_EQ(reports(), "") << trace();
    expect_at_rest();
}

// The other way round: a key that was a letter when it went down is still
// that letter when it comes up with the layer on.
TEST_F(Mouse, a_letter_held_across_the_entry_is_still_that_letter) {
    down(kRight, 300);  // home row: held this long it is its modifier
    under("Sys", "j");
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
    up(kRight, 300);

    EXPECT_EQ(mouse(), "") << trace();
    expect_still();

    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Buttons
// ---------------------------------------------------------------------------

TEST_F(Mouse, a_click_is_one_press_and_one_release) {
    mouse_on();
    settled(kClick);
    settled(kClick);

    EXPECT_EQ(buttons(), "Button1 | - | Button1 | -") << trace();
    EXPECT_EQ(steps('x'), "") << trace();
    EXPECT_EQ(steps('y'), "") << trace();

    mouse_off();
    expect_at_rest();
}

// Two different buttons are kept apart, whichever is let go first.
TEST_F(Mouse, two_buttons_overlap_without_disturbing_each_other) {
    mouse_on();
    down(kClick, 100);
    down(kMiddle, 100);
    up(kClick, 100);
    up(kMiddle, 300);

    down(kClick, 100);
    down(kMiddle, 100);
    up(kMiddle, 100);
    up(kClick, 300);

    EXPECT_EQ(buttons(), "Button1 | Button1+Button3 | Button3 | - | Button1 | Button1+Button3 | Button1 | -") << trace();

    mouse_off();
    expect_at_rest();
}

// A drag: the button stays down through movement in every direction and
// through a scroll, and comes up when its key does.
TEST_F(Mouse, a_held_button_survives_movement_in_every_direction) {
    mouse_on();
    down(kClick, 100);
    for (const char *direction : {kRight, kDown, kLeft, kUp, kWheelDown, kWheelUp}) {
        down(direction, 150);
        EXPECT_NE(last_mouse().find("Button1"), std::string::npos) << direction << "\n" << trace();
        up(direction, 50);
    }
    down(kRight, 20);
    down(kDown, 150);
    EXPECT_EQ(last_mouse(), "Right+Down+Button1") << trace();
    up(kRight, 20);
    up(kDown, 50);
    up(kClick, 300);

    EXPECT_EQ(buttons(), "Button1 | -") << trace();
    EXPECT_EQ(mouse(), "Button1 Right Down Left Up WheelDown WheelUp") << trace();
    expect_still();

    mouse_off();
    expect_at_rest();
}

// The home-row modifiers of the left hand are still there with the layer on:
// Shift, Ctrl, Alt or Gui held, then a click.
TEST_F(Mouse, a_modifier_of_the_left_hand_goes_with_a_click) {
    mouse_on();
    for (const char *mod : {"s", "c", "n", "t"}) {
        down(mod, 300);
        settled(kClick);
        up(mod, 300);
    }

    EXPECT_EQ(reports(), "Alt | - | Ctrl | - | Gui | - | Shift | -") << trace();
    EXPECT_EQ(buttons(), "Button1 | - | Button1 | - | Button1 | - | Button1 | -") << trace();

    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// The left button, twice
// ---------------------------------------------------------------------------

// H is the left button as well: a tap of it clicks, like U.
TEST_F(Mouse, a_tap_of_h_clicks_like_u) {
    mouse_on();
    settled(kDrag);
    settled(kClick);

    EXPECT_EQ(buttons(), "Button1 | - | Button1 | -") << trace();
    EXPECT_EQ(reports(), "") << trace();

    mouse_off();
    expect_at_rest();
}

// What H is there for: the pinky holds the button and the other three
// fingers reach all eight directions. The button stays down from the first
// to the last of them, and comes up once.
TEST_F(Mouse, a_drag_from_h_reaches_all_eight_directions) {
    mouse_on();
    down(kDrag, 100);

    const std::pair<const char *, const char *> ways[] = {
        {kRight, nullptr}, {kRight, kDown}, {kDown, nullptr}, {kDown, kLeft}, {kLeft, nullptr}, {kLeft, kUp}, {kUp, nullptr}, {kUp, kRight},
    };
    for (const auto &way : ways) {
        const int x = travelled('x'), y = travelled('y');
        down(way.first, 20);
        if (way.second) down(way.second, 20);
        idle_for(150);
        EXPECT_NE(last_mouse().find("Button1"), std::string::npos) << way.first << "\n" << trace();
        up(way.first, 20);
        if (way.second) up(way.second, 20);
        EXPECT_TRUE(travelled('x') != x || travelled('y') != y) << way.first << ": the pointer did not move\n" << trace();
        expect_still(100);
    }
    up(kDrag, 300);

    EXPECT_EQ(buttons(), "Button1 | -") << trace();
    EXPECT_EQ(mouse(), "Button1 Right Down Left Up") << trace();
    EXPECT_EQ(reports(), "") << trace();

    mouse_off();
    expect_at_rest();
}

// U and H are ONE button, and QMK keeps no count of the keys that hold it.
// With both down, letting either go releases the button although the other
// is still held; the design note accepts that. The key still held does
// nothing more when it comes up.
TEST_F(Mouse, u_and_h_overlapping_share_one_button) {
    mouse_on();
    for (const auto &order : {std::make_pair(kClick, kDrag), std::make_pair(kDrag, kClick)}) {
        forget();
        down(order.first, 100);
        down(order.second, 100);
        EXPECT_EQ(last_mouse(), "Button1") << trace();

        up(order.first, 100);
        EXPECT_EQ(last_mouse(), "-") << order.first << " let go first: the button is still down\n" << trace();
        up(order.second, 300);
        EXPECT_EQ(buttons(), "Button1 | -") << trace();

        forget();
        down(order.first, 100);
        down(order.second, 100);
        up(order.second, 100);
        EXPECT_EQ(last_mouse(), "-") << order.second << " let go first: the button is still down\n" << trace();
        up(order.first, 300);
        EXPECT_EQ(buttons(), "Button1 | -") << trace();
    }

    mouse_off();
    expect_at_rest();
}

// The same during a drag: H held, a click of U in the middle of it. The
// click's release ends the drag. Pressing U again takes the button back.
TEST_F(Mouse, a_click_of_u_during_a_drag_from_h_ends_the_drag) {
    mouse_on();
    down(kDrag, 100);
    down(kRight, 100);
    settled(kClick);
    EXPECT_EQ(last_mouse(), "Right") << trace();

    down(kClick, 100);
    EXPECT_EQ(last_mouse(), "Right+Button1") << trace();
    up(kRight, 50);
    up(kClick, 50);
    up(kDrag, 300);

    EXPECT_EQ(buttons(), "Button1 | - | Button1 | -") << trace();
    expect_still();

    mouse_off();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Chords
// ---------------------------------------------------------------------------

// The chords of the left hand still type with the layer on. Those of the
// right hand are made of positions the layer has taken, and are gone: Esc
// with A is a scroll and a movement, not a k.
TEST_F(Mouse, the_left_hand_still_chords_and_the_right_hand_does_not) {
    mouse_on();
    chord("t", "k");
    idle_for(300);
    EXPECT_EQ(text(), "q") << trace();
    EXPECT_EQ(mouse(), "") << trace();

    chord("Esc", "a");
    idle_for(300);
    EXPECT_EQ(text(), "q") << trace();
    EXPECT_NE(mouse(), "") << trace();
    expect_still();

    mouse_off();
    expect_at_rest();
}

}  // namespace
