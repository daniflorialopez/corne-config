// Event-level tests for the Sys layer and for the Mouse layer it opens,
// written for the SYS design of 28 December 2026.
//
// The layout is that design's: playback on the right home row under the four
// fingers (Previous, Play/Pause, Next, Stop on A E I H), Print Screen on P,
// and Magic and Enter dead. Before it, playback began one key further in, on
// Magic, and Print Screen was on Enter.
//
//   - every position under both Sys keys, in both release orders: what goes
//     to the host as a key, as a consumer report (media, volume, brightness)
//     or not at all, and that a dead position blocks the letter beneath it;
//   - the modes: Vibranium and QWERTY as the default layer, the Mouse layer
//     and its exit, the chords switch -- and Hand Swap, which has no key any
//     more;
//   - Boot, on both extra-column keys, with either Sys key held;
//   - the Mouse layer on its own and with a Sys key held over it;
//   - the layer order, the thumbs that pass through, and what a Sys command
//     does to Repeat, Reverse Repeat and the adaptive keys.
//
// The Sys lock is not here: test_sys_lock.cpp has that.
//
// Keys carry their base-layer names whatever layer is active, also in QWERTY:
// "n" is the physical N key, which is Volume Up while Sys is held. "Sys" is
// the left Sys key and "SysRight" the right one.
//
// Still synthetic: no keyboard and no host. What a host DOES with a consumer
// report or a Print Screen is not something these can show.

#include "events.hpp"

#include <tuple>

namespace {

class Sys : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    // One key with another held: a Sys key, or a thumb.
    void under(const std::string &hold, const std::string &name) {
        down(hold, 300);
        settled(name);
        up(hold, 300);
    }

    void sys(const std::string &name) { under("Sys", name); }
    void nav(const std::string &name) { under("Repeat", name); }
    void repeat() { settled("Repeat"); }

    void mouse_on() {
        sys("j");
        ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
        forget();
    }

    void qwerty_on() {
        sys("g");
        ASSERT_TRUE(vib_default_layer_is("QWERTY")) << trace();
        forget();
    }

    // Nothing held at the host, and the keyboard as it was switched on:
    // Vibranium, no layer, chords on, hands not swapped, no Boot.
    void expect_at_rest() {
        EXPECT_EQ(last_report(), "-") << trace();
        EXPECT_EQ(last_extra(), "-") << trace();
        EXPECT_EQ(last_mouse(), "-") << trace();
        EXPECT_FALSE(vib_layer_on("SYS")) << trace();
        EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
        EXPECT_TRUE(vib_default_layer_is("BASE")) << trace();
        EXPECT_TRUE(vib_combos_on()) << trace();
        EXPECT_FALSE(vib_hands_swapped()) << trace();
        EXPECT_EQ(boots(), 0) << trace();
    }

    // Nothing at all reached the host.
    void expect_silence() {
        EXPECT_EQ(reports(), "") << trace();
        EXPECT_EQ(extras(), "") << trace();
        EXPECT_EQ(mouse(), "") << trace();
        EXPECT_EQ(text(), "") << trace();
    }
};

const char *const holds[] = {"Sys", "SysRight"};

// ---------------------------------------------------------------------------
// The positions that send something to the host, or nothing at all
// ---------------------------------------------------------------------------

struct Cell {
    const char *name;   // base-layer name of the physical key
    const char *keys;   // the keyboard reports it makes: "PrtSc | -", or ""
    const char *extra;  // the consumer reports it makes: "Vol+ | -", or ""
};

void PrintTo(const Cell &cell, std::ostream *os) {
    *os << cell.name;
}

// Twenty-five of the thirty-two. The other seven change the keyboard instead
// and have tests of their own below: M and G (the default layer), J (Mouse),
// F (the chords), V (the Compose key, which the host model wants finished),
// and the two Boot keys.
const Cell cells[] = {
    {"x", "", ""},
    {"w", "", ""},
    {"Enter", "", ""},
    {"Esc", "ScrLk | -", ""},
    {"Period", "Pause | -", ""},
    {"Comma", "", ""},
    {"Apostrophe", "", ""},

    {"s", "", "Mute | -"},
    {"c", "", "Vol- | -"},
    {"n", "", "Vol+ | -"},
    {"t", "", "Bri- | -"},
    {"k", "", "Bri+ | -"},
    {"Magic", "", ""},
    {"a", "", "Prev | -"},
    {"e", "", "Play | -"},
    {"i", "", "Next | -"},
    {"h", "", "Stop | -"},

    {"p", "PrtSc | -", ""},
    {"l", "", ""},
    {"d", "NumLk | -", ""},
    {"More", "", ""},
    {"u", "", ""},
    {"o", "", ""},
    {"y", "", ""},
    {"b", "", ""},
};

class SysCell : public Sys, public testing::WithParamInterface<std::tuple<Cell, const char *, bool>> {};

// The key goes down with Sys held, and the two are let go in either order.
// One press and one release reach the host, of the right thing, and nothing
// else: no letter from the layer beneath, nothing left held.
TEST_P(SysCell, sends_one_press_and_one_release_and_nothing_else) {
    const Cell       &cell       = std::get<0>(GetParam());
    const std::string hold       = std::get<1>(GetParam());
    const bool        hold_first = std::get<2>(GetParam());

    down(hold, 300);
    down(cell.name, 60);
    if (hold_first) {
        up(hold, 300);
        up(cell.name, 300);
    } else {
        up(cell.name, 300);
        up(hold, 300);
    }

    EXPECT_EQ(reports(), cell.keys) << trace();
    EXPECT_EQ(extras(), cell.extra) << trace();
    EXPECT_EQ(mouse(), "") << trace();
    EXPECT_EQ(text(), "") << trace();
    expect_at_rest();
}

std::string cell_name(const testing::TestParamInfo<std::tuple<Cell, const char *, bool>> &info) {
    return std::string(std::get<0>(info.param).name) + "_under_" + std::get<1>(info.param) + (std::get<2>(info.param) ? "_let_go_first" : "");
}

INSTANTIATE_TEST_SUITE_P(Each, SysCell, testing::Combine(testing::ValuesIn(cells), testing::ValuesIn(holds), testing::Bool()), cell_name);

// The same key twice is two presses: nothing latches.
TEST_F(Sys, a_command_tapped_twice_is_sent_twice) {
    down("Sys", 300);
    settled("n");
    settled("n");
    settled("Esc");
    settled("Esc");
    up("Sys", 300);

    EXPECT_EQ(extras(), "Vol+ | - | Vol+ | -") << trace();
    EXPECT_EQ(reports(), "ScrLk | - | ScrLk | -") << trace();
    expect_at_rest();
}

// A volume key held down stays down at the host for as long as it is held.
TEST_F(Sys, a_held_volume_key_stays_down_until_it_is_let_go) {
    down("SysRight", 300);
    down("c", 900);
    EXPECT_EQ(last_extra(), "Vol-") << trace();
    up("c", 300);
    up("SysRight", 300);

    EXPECT_EQ(extras(), "Vol- | -") << trace();
    expect_at_rest();
}

// V is the Compose key itself, for a sequence typed by hand.
TEST_F(Sys, v_is_the_compose_key) {
    for (const char *hold : holds) {
        forget();
        under(hold, "v");
        EXPECT_EQ(reports(), "Compose | -") << hold << "\n" << trace();
        settled("Apostrophe");
        settled("a");
    }

    EXPECT_EQ(text(), "\xC3\xA1\xC3\xA1") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// The thumbs and the Sys keys themselves pass through
// ---------------------------------------------------------------------------

TEST_F(Sys, the_thumbs_are_what_they_are_on_the_base_layer) {
    settled("x");
    down("Sys", 300);
    settled("Space");
    settled("r");
    settled("Bspc");
    settled("Repeat");
    up("Sys", 300);

    // x, a space, r, the r erased, and Repeat: another Backspace.
    EXPECT_EQ(text(), "x") << trace();
    EXPECT_EQ(chords(), "X Space R Bspc Bspc") << trace();
    expect_at_rest();
}

TEST_F(Sys, caps_word_can_be_switched_on_with_sys_held) {
    down("Sys", 300);
    settled("CapsWord");
    up("Sys", 300);
    settled("b");
    settled("Space");
    settled("b");

    EXPECT_EQ(text(), "B b") << trace();
    expect_at_rest();
}

// Arcane with a Sys key held is Arcane with nothing to act on.
TEST_F(Sys, arcane_under_a_sys_key_does_nothing) {
    settled("t");
    down("Sys", 300);
    settled("Arcane");
    up("Sys", 300);
    settled("Arcane");

    EXPECT_EQ(text(), "t") << trace();
    expect_at_rest();
}

TEST_F(Sys, both_sys_keys_together_are_still_sys) {
    down("Sys", 300);
    down("SysRight", 300);
    settled("n");
    EXPECT_EQ(extras(), "Vol+ | -") << trace();
    up("SysRight", 300);
    up("Sys", 300);

    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), "") << trace();
    expect_at_rest();
}

// QMK's momentary layer has no count: letting either of two Sys keys go ends
// the layer, although the other is still down. The Tab key is a Tab again.
TEST_F(Sys, letting_one_of_two_sys_keys_go_ends_the_layer) {
    down("Sys", 300);
    down("SysRight", 300);
    up("Sys", 300);
    EXPECT_FALSE(vib_layer_on("SYS")) << trace();
    settled("Tab");
    settled("n");
    up("SysRight", 300);

    EXPECT_EQ(chords(), "Tab N") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// The default layer: Vibranium and QWERTY
// ---------------------------------------------------------------------------

// G selects QWERTY, when it is let go. In QWERTY the X key is a q, both Sys
// keys are where they were, and the physical M key -- the e of QWERTY --
// brings Vibranium back.
TEST_F(Sys, g_selects_qwerty_and_the_physical_m_key_brings_vibranium_back) {
    for (const char *hold : holds) {
        down(hold, 300);
        down("g", 60);
        EXPECT_TRUE(vib_default_layer_is("BASE")) << hold << ": on the press already\n" << trace();
        up("g", 300);
        EXPECT_TRUE(vib_default_layer_is("QWERTY")) << hold << "\n" << trace();
        up(hold, 300);

        settled("x");
        settled("m");

        under(hold, "m");
        EXPECT_TRUE(vib_default_layer_is("BASE")) << hold << "\n" << trace();
        settled("x");
        settled("m");
        settled("Space");
    }

    EXPECT_EQ(text(), "qexm qexm ") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_at_rest();
}

TEST_F(Sys, m_on_vibranium_changes_nothing) {
    sys("m");
    settled("x");

    EXPECT_EQ(text(), "x") << trace();
    expect_at_rest();
}

// From QWERTY the layer is the same one, under either key.
TEST_F(Sys, the_layer_is_the_same_from_qwerty) {
    qwerty_on();
    for (const char *hold : holds) {
        down(hold, 300);
        settled("n");
        settled("Esc");
        settled("h");
        settled("Comma");
        up(hold, 300);
    }

    EXPECT_EQ(extras(), "Vol+ | - | Stop | - | Vol+ | - | Stop | -") << trace();
    EXPECT_EQ(reports(), "ScrLk | - | ScrLk | -") << trace();
    EXPECT_EQ(text(), "") << trace();

    under("SysRight", "m");
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// F: the chords switch
// ---------------------------------------------------------------------------

TEST_F(Sys, f_switches_the_chords_off_and_on) {
    chord("e", "o");
    pause();

    under("SysRight", "f");
    EXPECT_FALSE(vib_combos_on()) << trace();
    chord("e", "o");
    pause();

    under("Sys", "f");
    EXPECT_TRUE(vib_combos_on()) << trace();
    chord("e", "o");

    EXPECT_EQ(text(), "veov") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// More: Hand Swap, which has no key
// ---------------------------------------------------------------------------

// Sys + More swapped the hands until SYS v1. The position is dead now, under
// either Sys key.
TEST_F(Sys, more_does_not_swap_the_hands) {
    for (const char *hold : holds) {
        under(hold, "More");
        EXPECT_FALSE(vib_hands_swapped()) << hold << "\n" << trace();
    }
    settled("a");

    EXPECT_EQ(text(), "a") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_at_rest();
}

// The feature itself is still in the firmware. Switched on from outside, the
// hands are swapped as they were: the physical A key is where T was. The
// physical V key is then where More was, and Sys with it is dead as well --
// there is no key that swaps them back either.
TEST_F(Sys, hand_swap_is_still_in_the_firmware_without_a_key) {
    vib_swap_hands(true);
    settled("a");
    sys("v");
    EXPECT_TRUE(vib_hands_swapped()) << trace();

    vib_swap_hands(false);
    settled("a");

    EXPECT_EQ(text(), "ta") << trace();
    EXPECT_EQ(extras(), "") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Boot
// ---------------------------------------------------------------------------

class SysBoot : public Sys, public testing::WithParamInterface<std::tuple<const char *, const char *>> {};

// Either Sys key with either of the two top extra-column keys. On a keyboard
// that is the last thing the firmware does; here the jump is counted.
TEST_P(SysBoot, a_sys_key_with_a_boot_key_asks_for_the_bootloader) {
    const std::string hold = std::get<0>(GetParam());
    const std::string boot = std::get<1>(GetParam());

    down(hold, 300);
    EXPECT_EQ(boots(), 0) << trace();
    down(boot, 60);
    EXPECT_EQ(boots(), 1) << trace();
    up(boot, 300);
    up(hold, 300);

    EXPECT_EQ(boots(), 1) << trace();
    expect_silence();
}

std::string boot_name(const testing::TestParamInfo<std::tuple<const char *, const char *>> &info) {
    return std::string(std::get<0>(info.param)) + "_with_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, SysBoot, testing::Combine(testing::ValuesIn(holds), testing::Values("Lang", "Tab")), boot_name);

// Without Sys the two keys are Lang and Tab.
TEST_F(Sys, without_sys_the_boot_keys_are_lang_and_tab) {
    settled("Tab");
    settled("Lang");
    settled("Enter");

    EXPECT_EQ(text(), "\t\xC3\xA1") << trace();
    EXPECT_EQ(boots(), 0) << trace();
    expect_at_rest();
}

// A Boot key that was down before Sys is the key it was.
TEST_F(Sys, a_tab_held_from_before_sys_is_still_a_tab) {
    down("Tab", 300);
    down("Sys", 300);
    up("Tab", 300);
    up("Sys", 300);

    EXPECT_EQ(reports(), "Tab | -") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Mouse
// ---------------------------------------------------------------------------

// J opens the Mouse layer when it is let go, and the same key closes it.
TEST_F(Sys, j_opens_the_mouse_layer_and_j_closes_it) {
    for (const char *hold : holds) {
        down(hold, 300);
        down("j", 60);
        EXPECT_FALSE(vib_layer_on("MOUSE")) << hold << ": on the press already\n" << trace();
        up("j", 300);
        EXPECT_TRUE(vib_layer_on("MOUSE")) << hold << "\n" << trace();
        up(hold, 300);
        EXPECT_TRUE(vib_layer_on("MOUSE")) << hold << "\n" << trace();
        EXPECT_FALSE(vib_layer_on("SYS")) << hold << "\n" << trace();

        settled("j");
        EXPECT_FALSE(vib_layer_on("MOUSE")) << hold << "\n" << trace();
    }
    settled("j");

    EXPECT_EQ(text(), "j") << trace();
    EXPECT_EQ(mouse(), "") << trace();
    expect_at_rest();
}

struct Pointer {
    const char *name;  // base-layer name of the physical key
    const char *does;  // what the pointer is asked to do
};

void PrintTo(const Pointer &pointer, std::ostream *os) {
    *os << pointer.name;
}

const Pointer pointers[] = {
    {"Enter", "WheelUp"},   {"Esc", "WheelLeft"}, {"Period", "Up"},   {"Comma", "WheelRight"},
    {"Magic", "WheelDown"}, {"a", "Left"},        {"e", "Down"},      {"i", "Right"},  {"h", "Button1"},
    {"u", "Button1"},       {"o", "Button2"},     {"y", "Button3"},
};

class MouseKey : public Sys, public testing::WithParamInterface<std::tuple<Pointer, const char *>> {};

// Every key of the Mouse layer: on its own, and with either Sys key held
// over it. Mouse is the higher layer, so its keys win, and no playback key
// of Sys shows through.
TEST_P(MouseKey, moves_the_pointer_and_sends_nothing_else) {
    const Pointer    &p    = std::get<0>(GetParam());
    const std::string hold = std::get<1>(GetParam());

    mouse_on();
    if (!hold.empty()) down(hold, 300);
    down(p.name, 200);
    up(p.name, 300);
    if (!hold.empty()) up(hold, 300);

    EXPECT_EQ(mouse(), p.does) << trace();
    EXPECT_EQ(last_mouse(), "-") << trace();
    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(extras(), "") << trace();
    EXPECT_EQ(text(), "") << trace();

    settled("j");
    expect_at_rest();
}

std::string pointer_name(const testing::TestParamInfo<std::tuple<Pointer, const char *>> &info) {
    const std::string hold = std::get<1>(info.param);
    return std::string(std::get<0>(info.param).name) + (hold.empty() ? "" : "_under_" + hold);
}

INSTANTIATE_TEST_SUITE_P(Each, MouseKey, testing::Combine(testing::ValuesIn(pointers), testing::Values("", "Sys", "SysRight")), pointer_name);

// Where Mouse has nothing of its own, Sys shows through a Sys key held over
// it: the left hand, and the positions Mouse leaves open on the right. Comma
// was one of those until MOUSE v1.1 and is pressed here still: it scrolls
// right now, Sys key or no Sys key.
TEST_F(Sys, with_mouse_on_a_sys_key_still_reaches_what_mouse_leaves_open) {
    mouse_on();
    for (const char *hold : holds) {
        down(hold, 300);
        settled("n");
        settled("d");
        settled("p");
        settled("b");
        settled("Comma");
        settled("More");
        up(hold, 300);
        EXPECT_FALSE(vib_hands_swapped()) << hold << "\n" << trace();
    }

    EXPECT_EQ(extras(), "Vol+ | - | Vol+ | -") << trace();
    EXPECT_EQ(reports(), "NumLk | - | PrtSc | - | NumLk | - | PrtSc | -") << trace();
    EXPECT_EQ(mouse(), "WheelRight") << trace();
    EXPECT_EQ(text(), "") << trace();

    settled("j");
    expect_at_rest();
}

// The row of the design notes, in one piece: Mouse on and a Sys key held. P is
// still Print Screen. Enter and Magic scroll, A E I move the pointer, H holds
// the left button and O is the right one (MOUSE v1.1), and none of the
// playback keys beneath them is sent.
TEST_F(Sys, with_mouse_on_and_sys_held_playback_does_not_show_through) {
    mouse_on();
    for (const char *hold : holds) {
        forget();
        down(hold, 300);
        for (const char *name : {"p", "Enter", "Magic", "a", "e", "i", "h", "o"}) {
            down(name, 200);
            up(name, 300);
        }
        up(hold, 300);

        EXPECT_EQ(reports(), "PrtSc | -") << hold << "\n" << trace();
        EXPECT_EQ(mouse(), "WheelUp WheelDown Left Down Right Button1 Button2") << hold << "\n" << trace();
        EXPECT_EQ(extras(), "") << hold << "\n" << trace();
        EXPECT_EQ(text(), "") << hold << "\n" << trace();
    }

    settled("j");
    expect_at_rest();
}

// With Mouse on and no Sys key held, the rest of the board types as usual.
TEST_F(Sys, with_mouse_on_the_left_hand_still_types) {
    mouse_on();
    settled("x");
    settled("Space");
    settled("n");
    settled("b");

    EXPECT_EQ(text(), "x nb") << trace();
    EXPECT_EQ(mouse(), "") << trace();

    settled("j");
    expect_at_rest();
}

// Sys + J from inside Mouse closes it, like J alone.
TEST_F(Sys, sys_j_closes_the_mouse_layer_too) {
    mouse_on();
    under("SysRight", "j");

    EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
    expect_silence();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// The layer order: Sys above Nav, Sym, Num and Lang
// ---------------------------------------------------------------------------

TEST_F(Sys, sys_covers_the_layers_beneath_it) {
    // Num, by the left inner thumb: A is 4 there, and Previous on Sys.
    down("r", 300);
    under("Sys", "a");
    up("r", 300);

    // Sym: A is "(".
    down("Space", 300);
    under("Sys", "a");
    up("Space", 300);

    // Nav: A is Left.
    down("Repeat", 300);
    under("Sys", "a");
    up("Repeat", 300);

    // A tapped Lang: N is the inverted question mark.
    settled("Lang");
    under("SysRight", "n");

    EXPECT_EQ(extras(), "Prev | - | Prev | - | Prev | - | Vol+ | -") << trace();
    EXPECT_EQ(reports(), "") << trace();
    EXPECT_EQ(text(), "") << trace();
    expect_at_rest();
}

// ---------------------------------------------------------------------------
// Repeat, Reverse Repeat and the adaptive keys around a Sys command
// ---------------------------------------------------------------------------

// A Sys key held and let go is no action: Repeat still has the x.
TEST_F(Sys, a_sys_key_alone_leaves_repeat_its_memory) {
    settled("x");
    down("Sys", 300);
    up("Sys", 300);
    repeat();

    EXPECT_EQ(text(), "xx") << trace();
    expect_at_rest();
}

// A command is an action Repeat cannot replay, so Repeat has nothing: it
// neither turns the volume up again nor reaches back to the x. This is the
// rule of 26 December ("Repeat never reaches back"), which the Sys layer
// follows like every other.
TEST_F(Sys, a_command_leaves_repeat_with_nothing) {
    settled("x");
    sys("n");
    repeat();
    repeat();

    EXPECT_EQ(text(), "x") << trace();
    EXPECT_EQ(extras(), "Vol+ | -") << trace();
    expect_at_rest();
}

TEST_F(Sys, a_key_command_is_not_replayed_either) {
    settled("x");
    under("SysRight", "Esc");
    repeat();

    EXPECT_EQ(text(), "x") << trace();
    EXPECT_EQ(reports(), "X | - | ScrLk | -") << trace();
    expect_at_rest();
}

// A dead position is a press like any other: nothing is sent, and Repeat has
// nothing left.
TEST_F(Sys, a_dead_position_leaves_repeat_with_nothing) {
    settled("x");
    sys("w");
    repeat();

    EXPECT_EQ(text(), "x") << trace();
    expect_at_rest();
}

// Reverse Repeat does not reach back past a command.
TEST_F(Sys, a_command_closes_reverse_repeat) {
    nav("a");
    sys("n");
    nav("More");

    EXPECT_EQ(chords(), "Left") << trace();
    expect_at_rest();
}

// A Sys key held and let go leaves a movement reversible, like any layer key.
TEST_F(Sys, a_sys_key_alone_leaves_reverse_repeat_standing) {
    nav("a");
    down("Sys", 300);
    up("Sys", 300);
    nav("More");

    EXPECT_EQ(chords(), "Left Right") << trace();
    expect_at_rest();
}

// Any press closes the adaptive context, a Sys key included.
TEST_F(Sys, a_sys_key_closes_the_adaptive_context) {
    settled("t");
    down("Sys", 300);
    up("Sys", 300);
    settled("Magic");
    settled("t");
    settled("Magic");

    EXPECT_EQ(text(), "tth") << trace();
    expect_at_rest();
}

}  // namespace
