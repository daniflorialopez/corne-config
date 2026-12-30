// The home-row holds of QWERTY. QWERTY design v2 of 30 December 2026.
//
//   - A S D F held are Alt Ctrl Gui Shift and J K L ; are Shift Gui Ctrl Alt:
//     Vibranium's modifiers on Vibranium's positions, left-hand codes on both
//     hands. G and H are plain. Tapped, each is its letter;
//   - their timing is Vibranium's: the same presses and releases on the same
//     positions come out the same way on both default layers;
//   - with a Shift and Fn, every printable character of US ASCII has a route,
//     all 95;
//   - Shift has to be down before Fn or Lang, where F and J are other keys;
//   - a tap is in the text history and a hold is not;
//   - J + G no longer makes Vibranium's z, and what the chords still do on
//     QWERTY is pinned at the end.
//
// The layout, Fn, the thumbs and Lang themselves are in test_qwerty.cpp.

#include "qwerty.hpp"

#include <set>
#include <tuple>

namespace {

struct HomeKey {
    const char *q;        // the key, by its QWERTY letter
    const char *mod;      // the modifier it is when held, as a report names it
    uint16_t    keycode;  // what the layer has to have there
    uint8_t     letter;   // what a tap sends
    bool        left;     // the hand it is on
};

void PrintTo(const HomeKey &key, std::ostream *os) {
    *os << key.q;
}

// A report names the left-hand modifiers Ctrl Shift Alt Gui and the right-hand
// ones RCtrl RShift RAlt RGui, so "Alt" below is the left Alt and no other.
const HomeKey home_keys[] = {
    {"a", "Alt", LALT_T(KC_A), KC_A, true},    {"s", "Ctrl", LCTL_T(KC_S), KC_S, true},
    {"d", "Gui", LGUI_T(KC_D), KC_D, true},    {"f", "Shift", LSFT_T(KC_F), KC_F, true},
    {"j", "Shift", LSFT_T(KC_J), KC_J, false}, {"k", "Gui", LGUI_T(KC_K), KC_K, false},
    {"l", "Ctrl", LCTL_T(KC_L), KC_L, false},  {";", "Alt", LALT_T(KC_SCLN), KC_SCLN, false},
};

// A plain key of each hand that is plain on Vibranium too, in no chord there
// and no adaptive key: W on the left, and the bottom right corner -- QWERTY's
// slash, Vibranium's b.
const char *const kLeftPlain  = "w";
const char *const kRightPlain = "/";

const char *other_hand(const HomeKey &key) {
    return key.left ? kRightPlain : kLeftPlain;
}

const char *same_hand(const HomeKey &key) {
    return key.left ? kLeftPlain : kRightPlain;
}

const std::string kLeftLetters = "qwertasdfgzxcvb";

// The Shift for a key: the one on the other hand.
const char *shift_for(const std::string &q) {
    return kLeftLetters.find(q) != std::string::npos ? "j" : "f";
}

class QwertyHolds : public Qwerty {
   public:
    // Keys rolled the way fast typing rolls them: each goes down 35 ms after
    // the one before and comes up 20 ms after the next has gone down, so two
    // are always down at once. A blank is the Space thumb.
    void roll(const std::string &keys) {
        std::string held;
        for (char c : keys) {
            const std::string now = c == ' ' ? std::string("Space") : at(std::string(1, c));
            down(now, 20);
            if (!held.empty()) up(held, 0);
            idle_for(15);
            held = now;
        }
        up(held, 300);
    }

    // Milliseconds from a key going down to the first report that has a key.
    int wait_of(const std::string &q) {
        forget();
        qdown(q, 1);
        int ms = 1;
        while (downs.empty() && ms < 400) {
            idle_for(1);
            ms++;
        }
        qup(q, 300);
        return ms;
    }
};

// ---------------------------------------------------------------------------
// The eight keys
// ---------------------------------------------------------------------------

// Read from the layer itself: eight mod-taps with left-hand modifier codes,
// and the two inner home keys plain.
TEST_F(QwertyHolds, the_home_row_is_eight_mod_taps_around_a_plain_g_and_h) {
    for (const HomeKey &key : home_keys) {
        EXPECT_EQ(vib_keycode_at("QWERTY", at(key.q).c_str()), key.keycode) << key.q;
    }
    EXPECT_EQ(vib_keycode_at("QWERTY", at("g").c_str()), KC_G);
    EXPECT_EQ(vib_keycode_at("QWERTY", at("h").c_str()), KC_H);

    // The same modifier as Vibranium has on the same position.
    for (const HomeKey &key : home_keys) {
        const uint16_t vibranium = vib_keycode_at("BASE", at(key.q).c_str());
        ASSERT_TRUE(IS_QK_MOD_TAP(vibranium)) << key.q;
        EXPECT_EQ(QK_MOD_TAP_GET_MODS(key.keycode), QK_MOD_TAP_GET_MODS(vibranium)) << key.q;
    }
}

class HomeHold : public QwertyHolds, public testing::WithParamInterface<HomeKey> {};

// Tapped, short or long, it is its letter: nothing is sent while it is down,
// and the letter comes when it is let go inside the tapping term.
TEST_P(HomeHold, tapped_it_is_its_letter) {
    const HomeKey &key = GetParam();

    for (const unsigned ms : {20u, 60u, 150u, 240u}) {
        forget();
        qdown(key.q, ms);
        EXPECT_EQ(reports(), "") << ms << "\n" << trace();
        qup(key.q, 300);
        ASSERT_EQ(downs.size(), 1u) << ms << "\n" << trace();
        EXPECT_EQ(downs[0].key, key.letter) << ms << "\n" << trace();
        EXPECT_EQ(downs[0].mods, 0) << ms << "\n" << trace();
        expect_clean();
    }
}

// Held alone past the tapping term it is its modifier, the left-hand one, and
// no letter: down at the term, up with the key.
TEST_P(HomeHold, held_alone_it_is_its_modifier_and_types_nothing) {
    const HomeKey &key = GetParam();

    qdown(key.q, 240);
    EXPECT_EQ(reports(), "") << trace();
    idle_for(20);
    EXPECT_EQ(last_report(), key.mod) << trace();
    idle_for(400);
    qup(key.q, 300);

    EXPECT_EQ(reports(), std::string(key.mod) + " | -") << trace();
    EXPECT_EQ(text(), "") << trace();
    expect_clean();
}

// With a key of the other hand it is a chord: held first and settled, and
// also pressed quickly, with the other key tapped inside it.
TEST_P(HomeHold, with_a_key_of_the_other_hand_it_is_a_chord) {
    const HomeKey    &key   = GetParam();
    const std::string other = at(other_hand(key));

    under(at(key.q), other);
    ASSERT_EQ(downs.size(), 1u) << trace();
    EXPECT_EQ(downs[0].mods, MOD_BIT(KC_LCTL) << (std::string(key.mod) == "Ctrl" ? 0 : std::string(key.mod) == "Shift" ? 1 : std::string(key.mod) == "Alt" ? 2 : 3)) << trace();
    expect_clean();

    forget();
    idle_for(500);
    qdown(key.q, 30);
    down(other, 40);
    up(other, 30);
    qup(key.q, 300);
    ASSERT_EQ(downs.size(), 1u) << trace();
    EXPECT_NE(downs[0].mods, 0) << "pressed quickly, the hold was taken for a tap\n" << trace();
    EXPECT_NE(downs[0].key, key.letter) << trace();
    expect_clean();
}

// With a key of its own hand pressed inside it, quickly, both are letters:
// Chordal Hold reads one hand as typing.
TEST_P(HomeHold, with_a_key_of_its_own_hand_pressed_quickly_both_are_letters) {
    const HomeKey    &key  = GetParam();
    const std::string same = at(same_hand(key));

    idle_for(500);
    qdown(key.q, 30);
    down(same, 40);
    up(same, 30);
    qup(key.q, 300);

    ASSERT_EQ(downs.size(), 2u) << trace();
    EXPECT_EQ(downs[0].key, key.letter) << trace();
    EXPECT_EQ(downs[0].mods | downs[1].mods, 0) << trace();
    expect_clean();
}

INSTANTIATE_TEST_SUITE_P(Each, HomeHold, testing::ValuesIn(home_keys));

// ---------------------------------------------------------------------------
// The timing is Vibranium's
// ---------------------------------------------------------------------------

// One way of pressing a home-row key X with a plain key O of the other hand
// or a plain key S of its own.
const char *const patterns[] = {
    "tap",
    "held_249_ms",
    "held_252_ms",
    "other_tapped_inside",          // X down, O down, O up, X up
    "other_rolled_over",            // X down, O down, X up, O up
    "same_tapped_inside",           // X down, S down, S up, X up
    "same_rolled_over",             // X down, S down, X up, S up
    "other_after_the_term",         // X down, 260 ms, O tapped, X up
    "other_inside_100_ms_after_a_letter",  // O tapped; X down 100 ms after that press; O tapped inside
    "other_inside_200_ms_after_a_letter",  // the same, 200 ms after
    "other_inside_long",            // X down, O down at 30 ms and up at 200 ms, X up
    "other_inside_at_the_term",     // X down, O down at 240 ms and up at 300 ms, X up
};

class HomeTiming : public QwertyHolds, public testing::WithParamInterface<std::tuple<HomeKey, const char *>> {
   public:
    // The presses and releases of one pattern, on the positions of the key.
    void play(const HomeKey &key, const std::string &pattern) {
        const std::string x = at(key.q);
        const std::string o = at(other_hand(key));
        const std::string s = at(same_hand(key));

        if (pattern == "tap") {
            down(x, 40);
            up(x, 300);
        } else if (pattern == "held_249_ms") {
            down(x, 249);
            up(x, 300);
        } else if (pattern == "held_252_ms") {
            down(x, 252);
            up(x, 300);
        } else if (pattern == "other_tapped_inside") {
            down(x, 30);
            down(o, 40);
            up(o, 30);
            up(x, 300);
        } else if (pattern == "other_rolled_over") {
            down(x, 30);
            down(o, 40);
            up(x, 30);
            up(o, 300);
        } else if (pattern == "same_tapped_inside") {
            down(x, 30);
            down(s, 40);
            up(s, 30);
            up(x, 300);
        } else if (pattern == "same_rolled_over") {
            down(x, 30);
            down(s, 40);
            up(x, 30);
            up(s, 300);
        } else if (pattern == "other_after_the_term") {
            down(x, 260);
            down(o, 40);
            up(o, 30);
            up(x, 300);
        } else if (pattern == "other_inside_100_ms_after_a_letter" || pattern == "other_inside_200_ms_after_a_letter") {
            down(o, 40);
            up(o, pattern == "other_inside_100_ms_after_a_letter" ? 60 : 160);
            down(x, 30);
            down(o, 40);
            up(o, 30);
            up(x, 300);
        } else if (pattern == "other_inside_long") {
            down(x, 30);
            down(o, 170);
            up(o, 30);
            up(x, 300);
        } else if (pattern == "other_inside_at_the_term") {
            down(x, 240);
            down(o, 60);
            up(o, 30);
            up(x, 300);
        } else {
            ADD_FAILURE() << "no such pattern: " << pattern;
        }
    }

    // What reached the host, with the letters left out: for every key press
    // which of the three keys it was and the modifiers that were down.
    std::string shape(const HomeKey &key, const std::string &layer) {
        const uint16_t x = vib_keycode_at(layer.c_str(), at(key.q).c_str());
        const uint16_t o = vib_keycode_at(layer.c_str(), at(other_hand(key)).c_str());
        const uint16_t s = vib_keycode_at(layer.c_str(), at(same_hand(key)).c_str());

        std::string out;
        for (const KeyDown &d : downs) {
            if (!out.empty()) out += " ";
            if (d.mods != 0) out += "mods" + std::to_string(d.mods) + "+";
            out += d.key == QK_MOD_TAP_GET_TAP_KEYCODE(x) ? "X" : d.key == o ? "O" : d.key == s ? "S" : "?";
        }
        return out.empty() ? "nothing" : out;
    }
};

// The same presses and releases, to the millisecond, on the same positions:
// once on Vibranium and once on QWERTY. What comes out has the same shape --
// the same keys in the same order under the same modifiers. Tap or hold is
// decided by the tapping term, Permissive Hold, Chordal Hold and Flow Tap,
// and none of those knows which of the two layers it is looking at.
TEST_P(HomeTiming, a_qwerty_home_key_is_decided_exactly_as_vibraniums_is) {
    const HomeKey    &key     = std::get<0>(GetParam());
    const std::string pattern = std::get<1>(GetParam());

    vib_default_layer("BASE");
    idle_for(500);
    forget();
    play(key, pattern);
    const std::string vibranium = shape(key, "BASE");
    EXPECT_EQ(last_report(), "-") << trace();

    vib_reset();
    host_reset();
    vib_default_layer("QWERTY");
    idle_for(500);
    forget();
    play(key, pattern);
    const std::string qwerty = shape(key, "QWERTY");

    EXPECT_EQ(qwerty, vibranium) << trace();
    EXPECT_EQ(qwerty.find('?'), std::string::npos) << qwerty;
    expect_clean();
}

std::string timing_name(const testing::TestParamInfo<std::tuple<HomeKey, const char *>> &info) {
    const std::string q = std::get<0>(info.param).q;
    return (q == ";" ? std::string("semicolon") : q) + "_" + std::get<1>(info.param);
}

INSTANTIATE_TEST_SUITE_P(Each, HomeTiming, testing::Combine(testing::ValuesIn(home_keys), testing::ValuesIn(patterns)), timing_name);

// What those shapes are, said once in QWERTY's own terms for the Shift on F:
// the cases a typist meets.
TEST_F(QwertyHolds, the_shift_on_f_case_by_case) {
    // Held and settled, then a key of the other hand: a capital.
    with("f", "u");
    EXPECT_EQ(typed(), "U") << trace();

    // Pressed quickly, the other key tapped inside it: a capital as well.
    idle_for(500);
    qdown("f", 30);
    tap(at("u"));
    qup("f", 300);
    EXPECT_EQ(typed(), "U") << trace();

    // Rolled over -- F let go before the other key is: two letters.
    idle_for(500);
    qdown("f", 30);
    qdown("u", 40);
    qup("f", 30);
    qup("u", 300);
    EXPECT_EQ(typed(), "fu") << trace();

    // A key of the same hand tapped inside it: two letters.
    idle_for(500);
    qdown("f", 30);
    tap(at("e"));
    qup("f", 300);
    EXPECT_EQ(typed(), "fe") << trace();
    expect_clean();
}

// Shift straight after a letter. Flow Tap reads a home-row key that goes
// down within 150 ms of the key before it as typing: it is a letter at once
// and cannot be a Shift. After a pause of more than that it can. Vibranium's
// own rule, on the same line.
TEST_F(QwertyHolds, shift_after_a_letter_needs_the_flow_tap_pause) {
    // i, then J down 100 ms after the i went down, a tapped inside it.
    idle_for(500);
    qdown("i", 40);
    qup("i", 60);
    qdown("j", 30);
    tap(at("a"));
    qup("j", 300);
    EXPECT_EQ(typed(), "ija") << "inside Flow Tap's 150 ms\n" << trace();

    // The same with J down 200 ms after the i went down.
    idle_for(500);
    qdown("i", 40);
    qup("i", 160);
    qdown("j", 30);
    tap(at("a"));
    qup("j", 300);
    EXPECT_EQ(typed(), "iA") << "after Flow Tap's 150 ms\n" << trace();

    // A capital after a space typed at speed is the same case.
    idle_for(500);
    qdown("Space", 40);
    qup("Space", 60);
    qdown("j", 30);
    tap(at("a"));
    qup("j", 300);
    EXPECT_EQ(typed(), " ja") << trace();

    // Holding it longer does not help. A J that went down inside the 150 ms
    // is a letter from that moment and stays one however long it is held:
    // what settles a Shift is the pause before it, not the time on the key.
    idle_for(500);
    qdown("i", 40);
    qup("i", 20);
    qdown("j", 300);
    tap(at("a"));
    qup("j", 300);
    EXPECT_EQ(typed(), "ija") << trace();
    expect_clean();
}

// ---------------------------------------------------------------------------
// Typing
// ---------------------------------------------------------------------------

// Home-row letters typed at speed are letters: one after the other, and
// rolled with two keys down at once.
TEST_F(QwertyHolds, quick_typing_on_the_home_row_is_text) {
    write("a sad lad asks dad; all fall; flask; jails; half a glass");
    EXPECT_EQ(typed(), "a sad lad asks dad; all fall; flask; jails; half a glass") << trace();
    EXPECT_FALSE(saw(MOD_MASK_CSAG)) << trace();

    for (const char *words : {"a sad lad asks dad;", "flask jails half", "salad; glad husk", "kafka shalt flag", "this is a quick word", "jk lj fd sa ;l ds"}) {
        idle_for(500);
        roll(words);
        EXPECT_EQ(typed(), words) << trace();
    }
    EXPECT_FALSE(saw(MOD_MASK_CSAG)) << "a modifier reached the host during plain typing\n" << trace();
    expect_clean();
}

// Ctrl + C and Ctrl + V with L held, settled and pressed quickly; and the
// same from the left hand's Ctrl with keys of the right.
TEST_F(QwertyHolds, ctrl_c_and_ctrl_v_with_l_held) {
    qdown("l", 300);
    hit("c");
    hit("v");
    qup("l", 300);
    EXPECT_EQ(chords(), "Ctrl+C Ctrl+V") << trace();
    expect_clean();

    forget();
    idle_for(500);
    qdown("l", 30);
    tap(at("c"));
    tap(at("v"));
    qup("l", 300);
    EXPECT_EQ(chords(), "Ctrl+C Ctrl+V") << trace();
    EXPECT_EQ(text(), "") << trace();
    expect_clean();

    forget();
    qdown("s", 300);
    hit("p");
    qup("s", 300);
    EXPECT_EQ(chords(), "Ctrl+P") << trace();
    expect_clean();
}

// Two holds of one hand and a key of the other: Ctrl + Shift + T.
TEST_F(QwertyHolds, two_holds_of_one_hand_and_a_key_of_the_other) {
    qdown("l", 300);
    qdown("j", 300);
    hit("t");
    qup("j", 100);
    qup("l", 300);

    EXPECT_EQ(chords(), "Ctrl+Shift+T") << trace();
    expect_clean();
}

// Caps Word capitalises the home-row letters like the others; the semicolon
// ends it, as it would on a plain key.
TEST_F(QwertyHolds, caps_word_with_the_home_row) {
    hit("CapsWord");
    write("salad");
    write(" salad");
    EXPECT_EQ(typed(), "SALAD salad") << trace();

    hit("CapsWord");
    write("as;as");
    EXPECT_EQ(typed(), "AS;as") << trace();
    expect_clean();
}

// ---------------------------------------------------------------------------
// All 95 printable characters
// ---------------------------------------------------------------------------

struct Route {
    char        c;      // the character
    const char *shift;  // "" or the home key held as Shift, first
    bool        fn;     // Fn held, after the Shift
    std::string key;    // then this key
};

void PrintTo(const Route &route, std::ostream *os) {
    *os << "char_" << static_cast<int>(route.c);
}

// One route for every character from the blank to the tilde, built from the
// design's tables: the letters, Shift with a letter of the other hand, Fn
// with the three rows, and Shift before Fn or with the four punctuation keys.
std::vector<Route> routes() {
    std::vector<Route> out;
    out.push_back({' ', "", false, "Space"});

    const std::string letters = "qwertyuiopasdfghjklzxcvbnm";
    for (char c : letters) {
        const std::string q(1, c);
        out.push_back({c, "", false, q});
        out.push_back({static_cast<char>(c - 'a' + 'A'), shift_for(q), false, q});
    }

    const std::string top = "qwertyuiop", home = "asdfghjkl;", bottom = "cvbnm,.";
    const std::string digits = "1234567890", marks = "!@#$%^&*()";
    const std::string plain = "`-=[]\\'", shifted = "~_+{}|\"";
    for (size_t i = 0; i < 10; i++) {
        out.push_back({digits[i], "", true, std::string(1, top[i])});
        out.push_back({marks[i], "", true, std::string(1, home[i])});
    }
    for (size_t i = 0; i < 7; i++) {
        const std::string q(1, bottom[i]);
        out.push_back({plain[i], "", true, q});
        out.push_back({shifted[i], shift_for(q), true, q});
    }

    const std::string punct = ";,./", punct_shifted = ":<>?";
    for (size_t i = 0; i < 4; i++) {
        const std::string q(1, punct[i]);
        out.push_back({punct[i], "", false, q});
        out.push_back({punct_shifted[i], "f", false, q});
    }
    return out;
}

// The table has each of the 95 once.
TEST_F(QwertyHolds, there_is_a_route_for_each_of_the_95_printable_characters) {
    std::set<char> seen;
    for (const Route &route : routes()) {
        EXPECT_TRUE(seen.insert(route.c).second) << "twice: " << route.c;
    }
    EXPECT_EQ(seen.size(), 95u);
    for (char c = ' '; c <= '~'; c++) {
        EXPECT_EQ(seen.count(c), 1u) << "no route for " << c;
    }
}

class Ascii : public QwertyHolds, public testing::WithParamInterface<Route> {};

// Each route typed: the Shift held until it has settled, then Fn, then the
// key, and everything let go in the reverse order. One character reaches the
// host, the right one, and nothing is left down or on.
TEST_P(Ascii, the_route_types_the_character) {
    const Route &route = GetParam();

    if (route.shift[0] != '\0') qdown(route.shift, 300);
    if (route.fn) qdown("Fn", 300);
    hit(route.key);
    if (route.fn) qup("Fn", 300);
    if (route.shift[0] != '\0') qup(route.shift, 300);

    EXPECT_EQ(text(), std::string(1, route.c)) << trace();
    EXPECT_EQ(downs.size(), 1u) << trace();
    expect_clean();
}

// The same at speed: the Shift, Fn and the key each 30 ms after the one
// before, the key tapped, and the holds let go. No waiting for anything to
// settle; the key tapped inside the Shift is what makes it one.
TEST_P(Ascii, the_route_works_pressed_quickly_too) {
    const Route &route = GetParam();

    idle_for(500);
    if (route.shift[0] != '\0') qdown(route.shift, 30);
    if (route.fn) qdown("Fn", 30);
    tap(route.key == "Space" ? std::string("Space") : at(route.key));
    if (route.fn) qup("Fn", 30);
    if (route.shift[0] != '\0') qup(route.shift, 30);
    idle_for(300);

    EXPECT_EQ(text(), std::string(1, route.c)) << trace();
    expect_clean();
}

INSTANTIATE_TEST_SUITE_P(Each, Ascii, testing::ValuesIn(routes()), [](const testing::TestParamInfo<Route> &info) { return "char_" + std::to_string(static_cast<int>(info.param.c)); });

// The slash position four ways: a slash, a question mark with Shift, Enter
// under Fn, and u with diaeresis after Lang.
TEST_F(QwertyHolds, the_slash_position_four_ways) {
    hit("/");
    with("f", "/");
    with("Fn", "/");
    hit("Lang");
    hit("/");

    EXPECT_EQ(text(), "/?\nü") << trace();
    expect_clean();
}

// ---------------------------------------------------------------------------
// Shift first
// ---------------------------------------------------------------------------

// With Fn already held, F and J are the marks of the Fn layer and no Shift:
// the key after them is not capital.
TEST_F(QwertyHolds, under_fn_f_and_j_are_marks_and_not_shift) {
    qdown("Fn", 300);
    qdown("f", 300);
    hit("u");
    qup("f", 300);
    qdown("j", 300);
    hit("e");
    qup("j", 300);
    qup("Fn", 300);

    EXPECT_EQ(text(), "$7&3") << trace();
    expect_clean();
}

// The same after Lang: F and J are its middle dot and its e with a grave, at
// once and however long they are held, and the Lang is spent on them.
TEST_F(QwertyHolds, after_lang_f_and_j_are_characters_and_not_shift) {
    for (const char *lang : lang_keys) {
        hit(lang);
        qdown("f", 300);
        EXPECT_EQ(last_report(), "-") << lang << "\n" << trace();
        hit("u");
        qup("f", 300);

        hit(lang);
        qdown("j", 300);
        hit("e");
        qup("j", 300);

        EXPECT_EQ(typed(), "·uèe") << lang << "\n" << trace();
        expect_clean();
    }
}

// Shift, then Fn, then the seven keys of the bottom row that have a second
// character; and whichever of the two holds is let go first, the next key is
// what the one still held makes it.
TEST_F(QwertyHolds, shift_then_fn_in_both_release_orders) {
    qdown("f", 300);
    qdown("Fn", 300);
    for (const char *q : {"n", "m", ",", "."}) hit(q);
    qup("Fn", 300);
    hit("n");
    qup("f", 300);
    EXPECT_EQ(typed(), "{}|\"N") << trace();

    qdown("j", 300);
    qdown("Fn", 300);
    for (const char *q : {"c", "v", "b"}) hit(q);
    qup("j", 300);
    hit("c");
    qup("Fn", 300);
    EXPECT_EQ(typed(), "~_+`") << trace();
    expect_clean();
}

// The same rule for the other three modifiers: held first, then Fn, then a
// key of the other hand. The shortcuts that need a key of the Fn layer.
TEST_F(QwertyHolds, a_modifier_then_fn_is_a_shortcut_with_a_key_of_the_fn_layer) {
    const struct {
        const char *hold;
        const char *q;
        const char *chord;
    } shortcuts[] = {
        {"l", "x", "Ctrl+Tab"}, {";", "x", "Alt+Tab"}, {"j", "x", "Shift+Tab"}, {"l", "q", "Ctrl+1"},
        {"k", "q", "Gui+1"},    {"s", "/", "Ctrl+Enter"}, {"f", "/", "Shift+Enter"}, {"a", "p", "Alt+0"},
    };
    for (const auto &s : shortcuts) {
        forget();
        qdown(s.hold, 300);
        qdown("Fn", 300);
        hit(s.q);
        qup("Fn", 300);
        qup(s.hold, 300);
        EXPECT_EQ(chords(), s.chord) << trace();
        expect_clean();

        // And pressed quickly, the key tapped inside both holds.
        forget();
        idle_for(500);
        qdown(s.hold, 30);
        qdown("Fn", 30);
        tap(at(s.q));
        qup("Fn", 30);
        qup(s.hold, 300);
        EXPECT_EQ(chords(), s.chord) << "quickly\n" << trace();
        expect_clean();
    }
    host_reset();
}

// Lang with a Shift already down gives the capital, from either Lang key:
// all 22 positions, the four that have no capital unchanged. The key after
// it, with Shift let go, is small again.
TEST_F(QwertyHolds, shift_then_lang_gives_the_capital) {
    const struct {
        const char *q;
        const char *out;
    } capitals[] = {
        {"e", "Ñ"}, {"r", "Ç"}, {"t", "ẞ"},      {"y", "Á"}, {"u", "É"}, {"i", "Í"}, {"o", "Ó"}, {"p", "Ú"},
        {"d", "¿"}, {"f", "·"}, {"g", "€"},      {"h", "À"}, {"j", "È"}, {"k", "Ì"}, {"l", "Ò"}, {";", "Ù"},
        {"c", "¡"},                              {"n", "Ä"}, {"m", "Ë"}, {",", "Ï"}, {".", "Ö"}, {"/", "Ü"},
    };
    EXPECT_EQ(sizeof capitals / sizeof capitals[0], 22u);

    for (const char *lang : lang_keys) {
        for (const auto &c : capitals) {
            qdown(shift_for(c.q), 300);
            hit(lang);
            hit(c.q);
            qup(shift_for(c.q), 300);
            hit("q");
            EXPECT_EQ(typed(), std::string(c.out) + "q") << lang << " + " << c.q << "\n" << trace();
        }
    }
    expect_clean();
}

// The same at speed with J and the Lang thumb: J, the thumb tapped inside
// it, the key, J let go. The tap inside is what makes the J a Shift.
TEST_F(QwertyHolds, shift_and_the_lang_thumb_pressed_quickly) {
    idle_for(500);
    qdown("j", 30);
    tap(at("Lang"));
    tap(at("e"));
    qup("j", 300);

    EXPECT_EQ(text(), "Ñ") << trace();
    expect_clean();
}

// F and the Lang key of the extra column are on one hand. Pressed quickly
// together Chordal Hold reads the F as a letter, so this is an f and then a
// Lang: the Shift has to have settled first, or be the J.
TEST_F(QwertyHolds, f_and_the_lang_key_above_it_pressed_quickly_is_an_f_and_a_lang) {
    idle_for(500);
    qdown("f", 30);
    tap(at("LangTop"));
    qup("f", 100);
    hit("y");

    EXPECT_EQ(text(), "fá") << trace();
    expect_clean();
}

// Straße: a capital from the right hand's Shift, three letters, Lang and the
// sharp s, and an e.
TEST_F(QwertyHolds, strasse) {
    for (const char *lang : lang_keys) {
        idle_for(500);
        qdown("j", 30);
        tap(at("s"));
        qup("j", 60);
        write("tra");
        tap(at(lang));
        write("te");
        EXPECT_EQ(typed(), "Straße") << lang << "\n" << trace();
        expect_clean();
    }
}

// ---------------------------------------------------------------------------
// With the other layers
// ---------------------------------------------------------------------------

// Mouse leaves the left hand alone, so its home row still holds modifiers,
// and they go with a click: Ctrl held on S, a click on M.
TEST_F(QwertyHolds, with_mouse_on_a_left_hand_hold_goes_with_a_click) {
    mouse_on();
    qdown("s", 300);
    EXPECT_EQ(last_report(), "Ctrl") << trace();
    hit("m");
    EXPECT_EQ(last_report(), "Ctrl") << trace();
    qup("s", 300);

    EXPECT_EQ(buttons(), "Button1 | -") << trace();
    EXPECT_EQ(reports(), "Ctrl | -") << trace();
    mouse_off();
    expect_clean();
}

// On Nav the left home row is four plain modifiers, as it was: Nav, F, and
// the arrow under J is a selection.
TEST_F(QwertyHolds, on_nav_the_left_home_row_is_plain_modifiers_still) {
    qdown("Nav", 300);
    qdown("f", 100);
    hit("j");
    qup("f", 100);
    qup("Nav", 300);

    EXPECT_EQ(chords(), "Shift+Left") << trace();
    expect_clean();
}

// ---------------------------------------------------------------------------
// The text history
// ---------------------------------------------------------------------------

// A tapped home-row key is a letter like any other for the keymap's Repeat
// memory and for QMK's own: remembered, as q and g are.
TEST_F(QwertyHolds, a_tap_is_in_the_text_history) {
    for (const HomeKey &key : home_keys) {
        hit("q");
        hit(key.q);
        EXPECT_EQ(vib_repeat_key(), key.letter) << key.q << "\n" << trace();
        EXPECT_EQ(vib_repeat_mods(), 0) << key.q << "\n" << trace();
        EXPECT_EQ(vib_qmk_last_key(), key.keycode) << key.q << "\n" << trace();
    }
    host_reset();
    expect_clean();
}

// A hold is not: it types nothing, so both memories still have the letter
// from before it. Held alone, and held for a chord that is let go again.
TEST_F(QwertyHolds, a_hold_is_not_in_the_text_history) {
    for (const HomeKey &key : home_keys) {
        hit("g");
        qdown(key.q, 400);
        EXPECT_EQ(vib_repeat_key(), KC_G) << key.q << "\n" << trace();
        EXPECT_EQ(vib_qmk_last_key(), KC_G) << key.q << "\n" << trace();
        qup(key.q, 300);
        EXPECT_EQ(vib_repeat_key(), KC_G) << key.q << "\n" << trace();
        EXPECT_EQ(vib_qmk_last_key(), KC_G) << key.q << "\n" << trace();
    }
    host_reset();
    expect_clean();
}

// ---------------------------------------------------------------------------
// Vibranium's chords, on QWERTY
// ---------------------------------------------------------------------------

// J + G was Vibranium's z chord, matched by keycode, and until QWERTY v2 it
// fired on QWERTY as well. J is a mod-tap now and no longer the chord's key:
// J and G rolled in either order, at any distance, are a j and a g.
TEST_F(QwertyHolds, j_and_g_rolled_are_a_j_and_a_g) {
    ASSERT_TRUE(vib_combos_on());
    for (const unsigned gap : {5u, 10u, 30u, 50u, 60u}) {
        idle_for(500);
        qdown("j", gap);
        qdown("g", 30);
        qup("j", 5);
        qup("g", 300);
        EXPECT_EQ(typed(), "jg") << gap << "\n" << trace();

        idle_for(500);
        qdown("g", gap);
        qdown("j", 30);
        qup("g", 5);
        qup("j", 300);
        EXPECT_EQ(typed(), "gj") << gap << "\n" << trace();
    }
    EXPECT_EQ(count(KC_Z), 0) << trace();
    expect_clean();
}

// Both down for a long time, and G tapped inside a J: no z either. The first
// is two letters; the second is what a home-row Shift does with a key of the
// other hand tapped inside it, a capital G.
TEST_F(QwertyHolds, j_and_g_held_together_or_nested_are_no_z_either) {
    idle_for(500);
    qdown("g", 10);
    qdown("j", 30);
    qup("j", 5);
    qup("g", 300);
    EXPECT_EQ(typed(), "gj") << trace();

    idle_for(500);
    qdown("j", 10);
    qdown("g", 30);
    qup("g", 5);
    qup("j", 300);
    EXPECT_EQ(typed(), "G") << trace();

    EXPECT_EQ(count(KC_Z), 0) << trace();
    expect_clean();
}

// PINNED, NOT WANTED. Vibranium's chords are still matched by keycode, and
// three QWERTY letters are still chord keys there: G, Y and U. A lone press
// of one waits out its chord term before it reaches the host; no chord can
// form, because the partner key is not on QWERTY. Escape, under Fn + Z, is a
// chord key as well. Every other plain letter is sent at once, and with the
// chords switched off (Sys + Z) so are these.
TEST_F(QwertyHolds, pinned_g_y_u_and_escape_still_wait_for_a_chord_that_cannot_come) {
    for (const char *q : {"q", "w", "e", "r", "t", "i", "o", "p", "h", "z", "x", "c", "v", "b", "n", "m", ",", ".", "/"}) {
        EXPECT_LE(wait_of(q), 2) << q;
    }
    for (const char *q : {"g", "y", "u"}) {
        const int ms = wait_of(q);
        EXPECT_GT(ms, 40) << q;
        EXPECT_LE(ms, 60) << q;
    }

    qdown("Fn", 300);
    const int escape = wait_of("z");
    const int tab    = wait_of("x");
    qup("Fn", 300);
    EXPECT_GT(escape, 40);
    EXPECT_LE(escape, 60);
    EXPECT_LE(tab, 2);

    with("Sys", "z");
    ASSERT_FALSE(vib_combos_on());
    for (const char *q : {"g", "y", "u"}) {
        EXPECT_LE(wait_of(q), 2) << q << " with the chords off";
    }
    with("Sys", "z");
    ASSERT_TRUE(vib_combos_on());
    host_reset();
    expect_clean();
}

// The wait never changes the order of what is typed: G, Y and U rolled with
// their neighbours come out in the order they went down.
TEST_F(QwertyHolds, the_wait_does_not_reorder_letters) {
    for (const char *words : {"guy", "yug", "ugly", "hug", "you", "gyu", "tug yu gh"}) {
        idle_for(500);
        roll(words);
        EXPECT_EQ(typed(), words) << trace();
    }
    expect_clean();
}

}  // namespace
