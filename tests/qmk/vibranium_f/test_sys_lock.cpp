// Event-level tests for the Sys lock of the SYS design of 28 December 2026.
//
//   on    hold Space until Sym is on, tap Arcane, let Space go
//   off   tap Arcane
//
//   - the gesture, and its two taps of Arcane sending nothing;
//   - where the line is: how long Space has to have been down, and the rolled
//     and nested Space + Arcane that must never lock;
//   - what "fresh and unmodified" keeps out: another key first, a modifier, a
//     layer that is already on, Mouse, QWERTY, swapped hands;
//   - locked, every key does what it does with a Sys key held -- compared
//     position by position, so this file does not care where the commands
//     are -- and the thumbs still pass through;
//   - Boot: only with a Sys KEY down, never by the lock alone, and never
//     after a Sys key has been let go;
//   - what ends the lock besides Arcane: a default layer, the Mouse layer,
//     waking up;
//   - Repeat, Reverse Repeat, the adaptive keys and Caps Word around it.
//
// The layer itself is in test_sys.cpp.
//
// Keys carry their base-layer names: "n" is the physical N key. "Sys" is the
// left Sys key and "SysRight" the right one.
//
// Still synthetic. The lock light is not tested: the test build has no LEDs.

#include "events.hpp"

#include <tuple>

extern "C" {
void vib_wake(void);
}

namespace {

class SysLock : public Events {
   public:
    void settled(const std::string &name) {
        down(name, 60);
        up(name, 300);
    }

    void under(const std::string &hold, const std::string &name) {
        down(hold, 300);
        settled(name);
        up(hold, 300);
    }

    void nav(const std::string &name) { under("Repeat", name); }
    void repeat() { settled("Repeat"); }

    // The gesture: Space down until Sym is on, Arcane tapped, Space let go.
    void lock() {
        down("Space", 300);
        settled("Arcane");
        up("Space", 300);
    }

    void unlock() { settled("Arcane"); }

    // Locked means: the Sys layer is on with no Sys key held.
    bool sys_on() { return vib_layer_on("SYS"); }

    // Everything that reached the host, in one string.
    std::string sent() {
        return "keys[" + reports() + "] consumer[" + extras() + "] mouse[" + mouse() + "] text[" + text() + "]";
    }

    const std::string nothing = "keys[] consumer[] mouse[] text[]";
};

const char *const holds[] = {"Sys", "SysRight"};
const char *const boot_keys[] = {"Lang", "Tab"};

// ---------------------------------------------------------------------------
// On and off
// ---------------------------------------------------------------------------

TEST_F(SysLock, space_held_then_arcane_locks_sys_and_arcane_unlocks_it) {
    down("Space", 300);
    EXPECT_FALSE(sys_on()) << trace();
    down("Arcane", 60);
    EXPECT_TRUE(sys_on()) << "the lock is made on the press\n" << trace();
    up("Arcane", 300);
    up("Space", 300);
    EXPECT_TRUE(sys_on()) << trace();
    EXPECT_FALSE(vib_layer_on("SYM")) << trace();
    EXPECT_EQ(sent(), nothing) << "the tap that locks sends nothing";

    settled("n");
    settled("n");
    EXPECT_TRUE(sys_on()) << trace();
    EXPECT_EQ(sent(), "keys[] consumer[Vol+ | - | Vol+ | -] mouse[] text[]");

    forget();
    down("Arcane", 60);
    EXPECT_FALSE(sys_on()) << "the lock ends on the press\n" << trace();
    up("Arcane", 300);
    EXPECT_EQ(sent(), nothing) << "the tap that unlocks sends nothing";

    settled("n");
    EXPECT_EQ(text(), "n") << trace();
}

TEST_F(SysLock, it_can_be_done_again_and_again) {
    for (int round = 0; round < 6; round++) {
        lock();
        EXPECT_TRUE(sys_on()) << "round " << round << "\n" << trace();
        unlock();
        EXPECT_FALSE(sys_on()) << "round " << round << "\n" << trace();
    }
    EXPECT_EQ(sent(), nothing);

    settled("t");
    settled("Magic");
    settled("Space");
    settled("Arcane");
    EXPECT_EQ(text(), "th I") << trace();
}

// Arcane is let go after Space: the lock was made on the press, so the order
// of the two releases does not matter.
TEST_F(SysLock, the_two_keys_may_be_let_go_in_either_order) {
    down("Space", 300);
    down("Arcane", 60);
    up("Space", 60);
    up("Arcane", 300);

    EXPECT_TRUE(sys_on()) << trace();
    EXPECT_EQ(sent(), nothing);
    unlock();
    EXPECT_FALSE(sys_on()) << trace();
}

// Still holding Space, a second Arcane takes the lock off again, and a third
// is an Arcane with nothing to do: one hold makes at most one lock.
TEST_F(SysLock, a_second_arcane_in_the_same_hold_unlocks_and_a_third_does_nothing) {
    down("Space", 300);
    settled("Arcane");
    EXPECT_TRUE(sys_on()) << trace();
    settled("Arcane");
    EXPECT_FALSE(sys_on()) << trace();
    settled("Arcane");
    EXPECT_FALSE(sys_on()) << trace();
    up("Space", 300);

    EXPECT_EQ(sent(), nothing);
}

// ---------------------------------------------------------------------------
// Where the line is
// ---------------------------------------------------------------------------

class SysLockAfter : public SysLock, public testing::WithParamInterface<unsigned> {};

// Arcane goes down this many milliseconds after Space. From the tapping term
// on, Sym was already on when it arrived, and it locks. Before that it is a
// roll or a nested tap, whatever QMK then makes of the Space, and it does
// not: it sends nothing, as it did before there was a lock.
TEST_P(SysLockAfter, arcane_locks_only_once_the_hold_had_settled) {
    const unsigned after = GetParam();

    down("Space", after);
    down("Arcane", 60);
    up("Arcane", 300);
    up("Space", 300);

    EXPECT_EQ(sys_on(), after >= TAPPING_TERM) << trace();
    EXPECT_EQ(sent(), nothing);

    if (sys_on()) unlock();
    EXPECT_FALSE(sys_on()) << trace();
}

INSTANTIATE_TEST_SUITE_P(Ms, SysLockAfter, testing::Values(20u, 60u, 100u, 150u, 200u, 240u, 249u, 250u, 251u, 300u, 600u, 2000u, 20000u));

// The same, with Arcane held on past the tapping term of the Space: QMK
// settles the Space as a hold by time, with the Arcane already waiting. It
// arrived before Sym was on, so it does not lock.
TEST_F(SysLock, an_arcane_that_was_waiting_when_the_hold_settled_does_not_lock) {
    idle_for(3000);  // the line is measured from the Space, not from zero
    down("Space", 200);
    down("Arcane", 400);
    EXPECT_FALSE(sys_on()) << trace();
    up("Arcane", 300);
    up("Space", 300);

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(sent(), nothing);
}

// Arcane tapped inside a short Space: Permissive Hold makes the Space a hold.
// That is a typing overlap, not the gesture.
TEST_F(SysLock, a_nested_tap_does_not_lock) {
    idle_for(3000);  // the line is measured from the Space, not from zero
    down("Space", 60);
    down("Arcane", 60);
    up("Arcane", 60);
    up("Space", 300);

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(sent(), nothing);
}

// A tapped Space and then Arcane is a space and "I", unhurried or rolled.
TEST_F(SysLock, a_tapped_space_then_arcane_is_still_a_space_and_an_i) {
    settled("Space");
    settled("Arcane");
    EXPECT_FALSE(sys_on()) << trace();

    settled("Space");
    down("Space", 40);
    down("Arcane", 30);
    up("Space", 30);
    up("Arcane", 300);
    EXPECT_FALSE(sys_on()) << trace();

    EXPECT_EQ(text(), " I  I") << trace();
}

TEST_F(SysLock, fast_space_then_arcane_is_still_a_space_and_an_i) {
    tap("Space");
    tap("Arcane");
    tap("Space");
    tap("Arcane");
    pause();

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(text(), " I I") << trace();
}

// A Space pressed straight after a letter is a typed space (Flow Tap) and
// holds no layer, however long it is then kept down. Arcane after it is the
// Arcane of a space.
TEST_F(SysLock, a_space_that_flow_tap_made_a_space_does_not_lock_however_long_it_is_held) {
    tap("t");
    down("Space", 600);
    EXPECT_FALSE(vib_layer_on("SYM")) << trace();
    settled("Arcane");
    up("Space", 300);

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(text(), "t I") << trace();
}

// Space let go before Arcane: there is no hold to lock from.
TEST_F(SysLock, space_let_go_before_arcane_does_not_lock) {
    down("Space", 300);
    up("Space", 100);
    settled("Arcane");

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(sent(), nothing);
}

// Arcane down first and Space held over it: nothing. (The Space comes well
// after the Arcane: within 150 ms Flow Tap would make it a typed space.)
TEST_F(SysLock, arcane_held_from_before_the_space_does_not_lock) {
    down("Arcane", 300);
    down("Space", 400);
    up("Arcane", 100);
    up("Space", 300);

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(sent(), nothing);
}

// ---------------------------------------------------------------------------
// Fresh: Arcane has to be the first key
// ---------------------------------------------------------------------------

// The two rows of the design note. Sym + W is "@" and Arcane makes it the
// euro sign; Sym + V is ";" and Arcane makes it the middle dot -- with Space
// still held at the Arcane, or let go before it.
TEST_F(SysLock, a_symbol_and_then_arcane_is_still_the_arcane_of_that_symbol) {
    down("Space", 300);
    settled("w");
    settled("Arcane");
    up("Space", 300);
    EXPECT_FALSE(sys_on()) << trace();
    settled("Space");

    under("Space", "w");
    settled("Arcane");
    EXPECT_FALSE(sys_on()) << trace();
    settled("Space");

    down("Space", 300);
    settled("v");
    settled("Arcane");
    up("Space", 300);
    EXPECT_FALSE(sys_on()) << trace();
    settled("Space");

    under("Space", "v");
    settled("Arcane");
    EXPECT_FALSE(sys_on()) << trace();

    EXPECT_EQ(text(), "\xE2\x82\xAC \xE2\x82\xAC \xC2\xB7 \xC2\xB7") << trace();
}

class SysLockFirst : public SysLock, public testing::WithParamInterface<const char *> {};

// Any key between the hold and the Arcane, also one that types nothing or
// that Sym does not even cover.
TEST_P(SysLockFirst, any_other_key_first_and_arcane_does_not_lock) {
    settled("x");  // something for the Backspace to erase
    down("Space", 300);
    settled(GetParam());
    settled("Arcane");
    up("Space", 300);

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(extras(), "") << trace();
}

INSTANTIATE_TEST_SUITE_P(Key, SysLockFirst, testing::Values("x", "Enter", "Bspc", "CapsWord", "Repeat", "r", "Tab", "Magic", "More"));

// ---------------------------------------------------------------------------
// Unmodified, and from Vibranium alone
// ---------------------------------------------------------------------------

class SysLockMod : public SysLock, public testing::WithParamInterface<const char *> {};

// Every home-row modifier, held from before the Space.
TEST_P(SysLockMod, a_modifier_held_and_the_gesture_does_not_lock) {
    down(GetParam(), 300);
    down("Space", 300);
    settled("Arcane");
    up("Space", 300);
    up(GetParam(), 300);

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(extras(), "") << trace();
    EXPECT_EQ(text(), "") << trace();
    EXPECT_EQ(downs.size(), 0u) << "a key reached the host\n" << trace();
}

INSTANTIATE_TEST_SUITE_P(Key, SysLockMod, testing::Values("s", "c", "n", "t", "a", "e", "i", "h"));

// A layer that is already on. Num by either of its keys, Nav, and a Sys key.
TEST_F(SysLock, another_layer_held_and_the_gesture_does_not_lock) {
    for (const char *layer : {"r", "o", "Repeat", "Sys", "SysRight"}) {
        down(layer, 300);
        down("Space", 300);
        settled("Arcane");
        up("Space", 300);
        up(layer, 300);

        EXPECT_FALSE(sys_on()) << layer << "\n" << trace();
    }
    EXPECT_EQ(sent(), nothing);
}

// A tapped Lang is a layer waiting for its key.
TEST_F(SysLock, a_tapped_lang_and_the_gesture_does_not_lock) {
    settled("Lang");
    lock();

    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(sent(), nothing);
}

TEST_F(SysLock, with_mouse_on_the_gesture_does_not_lock) {
    under("Sys", "j");
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();

    lock();
    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
    EXPECT_EQ(sent(), nothing);

    settled("j");
    EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
}

// QWERTY has no Arcane and Space is no layer key there. The key where Arcane
// would be is a Lang key (QWERTY v2; a second Space until then), and the
// right inner thumb holds QWERTY's Fn layer. Neither thumb held with that key
// locks anything: the space is the Space thumb's own, and the q at the end
// uses up the Lang that was tapped.
TEST_F(SysLock, in_qwerty_there_is_no_lock) {
    under("Sys", "g");
    ASSERT_TRUE(vib_default_layer_is("QWERTY")) << trace();
    forget();

    down("Repeat", 300);
    settled("Arcane");
    up("Repeat", 300);
    EXPECT_FALSE(sys_on()) << trace();

    down("Space", 300);
    settled("Arcane");
    up("Space", 300);
    EXPECT_FALSE(sys_on()) << trace();
    settled("x");

    EXPECT_EQ(text(), " q") << trace();
    EXPECT_EQ(extras(), "") << trace();

    under("Sys", "m");
    EXPECT_TRUE(vib_default_layer_is("BASE")) << trace();
}

// Hands swapped, the gesture mirrored: the physical Arcane key is Space/Sym
// and the physical Space key is Arcane.
TEST_F(SysLock, with_the_hands_swapped_the_gesture_does_not_lock) {
    vib_swap_hands(true);
    down("Arcane", 300);
    ASSERT_TRUE(vib_layer_on("SYM")) << "the mirrored Space is not holding Sym\n" << trace();
    settled("Space");
    up("Arcane", 300);
    EXPECT_FALSE(sys_on()) << trace();

    lock();
    EXPECT_FALSE(sys_on()) << trace();
    vib_swap_hands(false);

    EXPECT_EQ(extras(), "") << trace();
}

// ---------------------------------------------------------------------------
// Locked: one map
// ---------------------------------------------------------------------------

class SysLockCell : public SysLock, public testing::WithParamInterface<const char *> {};

// Every position that sends something or nothing, wherever the commands are:
// first with a Sys key held, then locked, and the two must be the same.
TEST_P(SysLockCell, does_locked_what_it_does_with_a_sys_key_held) {
    under("Sys", GetParam());
    const std::string held = sent();
    forget();

    lock();
    ASSERT_TRUE(sys_on()) << trace();
    settled(GetParam());
    const std::string locked = sent();
    EXPECT_EQ(last_report(), "-") << trace();
    EXPECT_EQ(last_extra(), "-") << trace();
    unlock();

    EXPECT_EQ(locked, held) << trace();
    EXPECT_EQ(text(), "") << "a letter came through\n" << trace();
    EXPECT_FALSE(sys_on()) << trace();
}

INSTANTIATE_TEST_SUITE_P(Key, SysLockCell, testing::Values("x", "w", "Enter", "Esc", "Period", "Comma", "Apostrophe", "s", "c", "n", "t", "k", "Magic", "a", "e", "i", "h", "p", "l", "d", "u", "o", "y", "b"));

// More, the position of Hand Swap. Whether it is bound or dead, it does
// locked what it does with a Sys key held.
TEST_F(SysLock, more_does_locked_what_it_does_with_a_sys_key_held) {
    under("Sys", "More");
    const bool swaps = vib_hands_swapped();
    vib_swap_hands(false);
    const std::string held = sent();
    forget();

    lock();
    ASSERT_TRUE(sys_on()) << trace();
    settled("More");
    EXPECT_EQ(vib_hands_swapped(), swaps) << trace();
    vib_swap_hands(false);
    const std::string locked = sent();
    unlock();

    EXPECT_EQ(locked, held) << trace();
    EXPECT_EQ(locked, nothing) << trace();
    EXPECT_FALSE(sys_on()) << trace();
}

// The Compose key, and the sequence finished once the lock is off.
TEST_F(SysLock, v_is_the_compose_key_when_locked) {
    lock();
    settled("v");
    EXPECT_EQ(reports(), "Compose | -") << trace();
    unlock();
    settled("Apostrophe");
    settled("e");

    EXPECT_EQ(text(), "\xC3\xA9") << trace();
}

TEST_F(SysLock, f_switches_the_chords_when_locked) {
    lock();
    settled("f");
    EXPECT_FALSE(vib_combos_on()) << trace();
    settled("f");
    EXPECT_TRUE(vib_combos_on()) << trace();
    unlock();

    EXPECT_EQ(sent(), nothing);
}

// The thumbs pass through, as they do with a Sys key held.
TEST_F(SysLock, the_thumbs_still_work_when_locked) {
    settled("x");
    lock();
    forget();
    settled("Space");
    settled("r");
    settled("Bspc");
    settled("Repeat");
    EXPECT_TRUE(sys_on()) << trace();
    unlock();

    // A space, r, the r erased, and Repeat: another Backspace.
    EXPECT_EQ(chords(), "Space R Bspc Bspc") << trace();
    EXPECT_EQ(text(), "x") << trace();
}

TEST_F(SysLock, caps_word_can_be_switched_on_when_locked) {
    lock();
    settled("CapsWord");
    unlock();
    settled("b");
    settled("Space");
    settled("b");

    EXPECT_EQ(text(), "B b") << trace();
}

// A key that is down when the lock goes is released as what it was.
TEST_F(SysLock, a_command_held_across_the_unlock_is_released) {
    lock();
    down("n", 200);
    EXPECT_EQ(last_extra(), "Vol+") << trace();
    unlock();
    up("n", 300);

    EXPECT_EQ(extras(), "Vol+ | -") << trace();
    EXPECT_EQ(text(), "") << trace();
    EXPECT_FALSE(sys_on()) << trace();
}

TEST_F(SysLock, a_key_command_held_across_the_unlock_is_released) {
    lock();
    down("Esc", 200);
    unlock();
    up("Esc", 300);

    EXPECT_EQ(reports(), "ScrLk | -") << trace();
    EXPECT_EQ(text(), "") << trace();
}

// A letter that is down when the lock is made is released as that letter.
TEST_F(SysLock, a_letter_held_across_the_lock_is_released) {
    down("x", 300);
    lock();
    EXPECT_TRUE(sys_on()) << trace();
    up("x", 300);
    unlock();

    EXPECT_EQ(reports(), "X | -") << trace();
}

// ---------------------------------------------------------------------------
// Locked, and a Sys key as well
// ---------------------------------------------------------------------------

class SysLockHold : public SysLock, public testing::WithParamInterface<const char *> {};

// A Sys key pressed and let go under the lock leaves the lock where it was.
TEST_P(SysLockHold, a_sys_key_let_go_leaves_the_lock_on) {
    lock();
    down(GetParam(), 300);
    settled("n");
    up(GetParam(), 300);
    EXPECT_TRUE(sys_on()) << trace();
    settled("n");
    unlock();
    EXPECT_FALSE(sys_on()) << trace();

    EXPECT_EQ(sent(), "keys[] consumer[Vol+ | - | Vol+ | -] mouse[] text[]");
}

// Unlocking with a Sys key down leaves the layer to that key.
TEST_P(SysLockHold, unlocking_under_a_sys_key_leaves_the_layer_to_the_key) {
    lock();
    down(GetParam(), 300);
    unlock();
    EXPECT_TRUE(sys_on()) << trace();
    settled("n");
    up(GetParam(), 300);
    EXPECT_FALSE(sys_on()) << trace();
    settled("n");

    EXPECT_EQ(sent(), "keys[N | -] consumer[Vol+ | -] mouse[] text[n]");
}

INSTANTIATE_TEST_SUITE_P(Key, SysLockHold, testing::ValuesIn(holds));

// ---------------------------------------------------------------------------
// Boot
// ---------------------------------------------------------------------------

class SysLockBoot : public SysLock, public testing::WithParamInterface<std::tuple<const char *, const char *>> {};

// The lock alone: both Boot keys are dead. Not Boot, and not the Lang and
// Tab beneath them either.
TEST_P(SysLockBoot, by_the_lock_alone_a_boot_key_does_nothing) {
    const std::string boot = std::get<1>(GetParam());

    lock();
    settled(boot);
    down(boot, 600);
    up(boot, 300);
    EXPECT_TRUE(sys_on()) << trace();
    unlock();

    EXPECT_EQ(boots(), 0) << trace();
    EXPECT_EQ(sent(), nothing);

    // No Lang was left waiting either: Enter is Enter, not an accented a.
    settled("Enter");
    EXPECT_EQ(chords(), "Enter") << trace();
}

// Locked, with a Sys key down: Boot.
TEST_P(SysLockBoot, locked_with_a_sys_key_down_it_is_boot) {
    const std::string hold = std::get<0>(GetParam());
    const std::string boot = std::get<1>(GetParam());

    lock();
    down(hold, 300);
    EXPECT_EQ(boots(), 0) << trace();
    down(boot, 60);
    EXPECT_EQ(boots(), 1) << trace();
    up(boot, 300);
    up(hold, 300);
    unlock();

    EXPECT_EQ(sent(), nothing);
}

// The Sys key let go again: Boot is disarmed, and stays so.
TEST_P(SysLockBoot, once_the_sys_key_is_let_go_it_is_dead_again) {
    const std::string hold = std::get<0>(GetParam());
    const std::string boot = std::get<1>(GetParam());

    lock();
    down(hold, 300);
    settled("n");
    up(hold, 300);
    settled(boot);
    settled("n");
    settled(boot);
    EXPECT_TRUE(sys_on()) << trace();
    unlock();

    EXPECT_EQ(boots(), 0) << trace();
    EXPECT_EQ(sent(), "keys[] consumer[Vol+ | - | Vol+ | -] mouse[] text[]");
}

// A Boot key that was already down, dead, when the Sys key arrives: Boot acts
// on its press, and that press is over.
TEST_P(SysLockBoot, a_boot_key_pressed_before_the_sys_key_stays_dead) {
    const std::string hold = std::get<0>(GetParam());
    const std::string boot = std::get<1>(GetParam());

    lock();
    down(boot, 200);
    down(hold, 300);
    up(boot, 200);
    up(hold, 300);
    unlock();

    EXPECT_EQ(boots(), 0) << trace();
    EXPECT_EQ(sent(), nothing);
}

// Two Sys keys down and one let go. Without the lock that ends the layer
// (test_sys.cpp); with it the layer stays, and Boot is disarmed all the same.
TEST_P(SysLockBoot, one_of_two_sys_keys_let_go_disarms_it) {
    const std::string hold  = std::get<0>(GetParam());
    const std::string other = hold == "Sys" ? "SysRight" : "Sys";
    const std::string boot  = std::get<1>(GetParam());

    lock();
    down(hold, 300);
    down(other, 300);
    up(hold, 300);
    settled(boot);
    EXPECT_EQ(boots(), 0) << trace();
    EXPECT_TRUE(sys_on()) << trace();
    up(other, 300);
    settled(boot);
    unlock();

    EXPECT_EQ(boots(), 0) << trace();
    EXPECT_EQ(sent(), nothing);
}

// ... and pressed again, it is armed again: a Sys key has just gone down.
TEST_P(SysLockBoot, a_sys_key_pressed_again_arms_it_again) {
    const std::string hold  = std::get<0>(GetParam());
    const std::string other = hold == "Sys" ? "SysRight" : "Sys";
    const std::string boot  = std::get<1>(GetParam());

    lock();
    down(hold, 300);
    down(other, 300);
    up(hold, 300);
    down(hold, 300);
    down(boot, 60);
    EXPECT_EQ(boots(), 1) << trace();
    up(boot, 300);
    up(hold, 300);
    up(other, 300);
    unlock();

    EXPECT_FALSE(sys_on()) << trace();
}

std::string lock_boot_name(const testing::TestParamInfo<std::tuple<const char *, const char *>> &info) {
    return std::string(std::get<0>(info.param)) + "_and_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, SysLockBoot, testing::Combine(testing::ValuesIn(holds), testing::ValuesIn(boot_keys)), lock_boot_name);

// After the lock has come and gone, Boot is what it was: a Sys key and a Boot
// key, and without the Sys key Lang and Tab.
TEST_F(SysLock, after_the_lock_boot_is_what_it_was) {
    lock();
    unlock();
    settled("Tab");
    EXPECT_EQ(boots(), 0) << trace();
    EXPECT_EQ(reports(), "Tab | -") << trace();

    under("SysRight", "Tab");
    EXPECT_EQ(boots(), 1) << trace();
}

// ---------------------------------------------------------------------------
// What ends the lock
// ---------------------------------------------------------------------------

// The design's row: locked, J, J. Mouse comes on and the lock is gone with
// it; the second J leaves Mouse, and nothing is left on.
TEST_F(SysLock, entering_mouse_ends_the_lock) {
    lock();
    settled("j");
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
    EXPECT_FALSE(sys_on()) << trace();

    settled("n");
    settled("j");
    EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
    EXPECT_FALSE(sys_on()) << "a hidden lock came back\n" << trace();

    settled("n");
    settled("Space");
    settled("Arcane");
    EXPECT_EQ(text(), "nn I") << trace();
    EXPECT_EQ(extras(), "") << trace();
    EXPECT_EQ(mouse(), "") << trace();
}

// Mouse entered with a Sys key held as well: the layer stays while the key
// is down, and goes with it.
TEST_F(SysLock, entering_mouse_under_a_sys_key_ends_the_lock_too) {
    lock();
    down("Sys", 300);
    settled("j");
    EXPECT_TRUE(vib_layer_on("MOUSE")) << trace();
    EXPECT_TRUE(sys_on()) << trace();
    up("Sys", 300);
    EXPECT_FALSE(sys_on()) << trace();

    settled("j");
    EXPECT_FALSE(vib_layer_on("MOUSE")) << trace();
    EXPECT_FALSE(sys_on()) << trace();
    EXPECT_EQ(sent(), nothing);
}

// The design's row: locked, G, then a Sys key with the physical M key.
// QWERTY, then Vibranium, and the lock is off after both.
TEST_F(SysLock, selecting_a_default_layer_ends_the_lock) {
    lock();
    down("g", 60);
    EXPECT_TRUE(sys_on()) << "QMK switches on the release, and so does the lock\n" << trace();
    up("g", 300);
    EXPECT_TRUE(vib_default_layer_is("QWERTY")) << trace();
    EXPECT_FALSE(sys_on()) << trace();
    settled("m");

    under("Sys", "m");
    EXPECT_TRUE(vib_default_layer_is("BASE")) << trace();
    EXPECT_FALSE(sys_on()) << trace();
    settled("m");

    EXPECT_EQ(text(), "em") << trace();
    EXPECT_EQ(extras(), "") << trace();
}

// Vibranium selected while it already is the default: the lock ends too.
TEST_F(SysLock, selecting_vibranium_again_ends_the_lock) {
    lock();
    settled("m");
    EXPECT_TRUE(vib_default_layer_is("BASE")) << trace();
    EXPECT_FALSE(sys_on()) << trace();
    settled("m");

    EXPECT_EQ(text(), "m") << trace();
}

// Waking up, or being connected again: unlocked.
TEST_F(SysLock, waking_up_ends_the_lock) {
    lock();
    vib_wake();
    EXPECT_FALSE(sys_on()) << trace();
    settled("n");

    vib_wake();
    settled("n");

    EXPECT_EQ(sent(), "keys[N | - | N | -] consumer[] mouse[] text[nn]");
}

// ---------------------------------------------------------------------------
// Repeat, Reverse Repeat, the adaptive keys, Caps Word
// ---------------------------------------------------------------------------

// Neither tap is an action: Repeat still has what it had.
TEST_F(SysLock, the_lock_leaves_repeat_its_memory) {
    settled("x");
    lock();
    unlock();
    repeat();

    EXPECT_EQ(text(), "xx") << trace();
}

// Locked, a command is what it is with a Sys key held: Repeat has nothing.
TEST_F(SysLock, a_command_under_the_lock_leaves_repeat_with_nothing) {
    settled("x");
    lock();
    settled("n");
    repeat();
    unlock();
    repeat();

    EXPECT_EQ(sent(), "keys[X | -] consumer[Vol+ | -] mouse[] text[x]");
}

// Reverse Repeat closes at any press of an adaptive key, and these two are
// presses of Arcane.
TEST_F(SysLock, the_lock_closes_reverse_repeat_as_any_arcane_does) {
    nav("a");
    lock();
    unlock();
    nav("More");

    EXPECT_EQ(chords(), "Left") << trace();
}

// The tap that unlocks is not an Arcane for the space typed under the lock,
// and it spends that space: the next Arcane has nothing either.
TEST_F(SysLock, the_unlocking_tap_spends_the_context) {
    lock();
    settled("Space");
    unlock();
    settled("Arcane");
    settled("a");
    settled("Arcane");

    EXPECT_EQ(text(), " \xC3\xA1") << trace();
}

// The tap that locks does not act on what was typed before the Space hold.
TEST_F(SysLock, the_locking_tap_does_not_act_on_the_letter_before) {
    settled("a");
    lock();
    unlock();
    settled("Arcane");

    EXPECT_EQ(text(), "a") << trace();
}

TEST_F(SysLock, caps_word_goes_on_across_the_lock) {
    settled("CapsWord");
    settled("b");
    lock();
    unlock();
    settled("b");
    settled("Space");
    settled("b");

    EXPECT_EQ(text(), "BB b") << trace();
}

}  // namespace
