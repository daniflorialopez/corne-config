// The QWERTY layer and its Fn layer. QWERTY design v2 of 30 December 2026.
//
//   - the thirty letter keys are QWERTY, and the other ten positions are Lang
//     and Nav twice each, Sys twice, Caps Word, Fn, Space and Backspace;
//   - Fn, the right inner thumb, holds a layer only QWERTY has: the digits on
//     the top row, their shifted marks on the home row, and on the bottom row
//     Esc Tab ` - = and [ ] \ ' Enter. A hold and nothing else;
//   - that thumb is Alt Repeat with either Nav key held, and the precision
//     thumb with Mouse on. Fn ranks above Nav and below Lang, Sys and Mouse;
//   - both Lang keys are the one-shot Lang there always was, with its 22
//     characters;
//   - the Sys lock and the second way into Mouse stay Vibranium's;
//   - Sys + E goes back to Vibranium, Sys + R selects QWERTY, and the choice
//     outlives a power cycle.
//
// Positions are named by what QWERTY has on them (qwerty.hpp). The home-row
// holds have their own file, test_qwerty_holds.cpp; nothing here depends on
// them, and everything here is tapped or held the way a plain key is.

#include "qwerty.hpp"

namespace {

// ---------------------------------------------------------------------------
// The layout
// ---------------------------------------------------------------------------

// The thirty letter keys, each half row by row from left to right.
TEST_F(Qwerty, the_thirty_letter_keys_type_qwerty) {
    for (const QKey &k : qletters) {
        hit(k.q);
    }

    EXPECT_EQ(text(), "qwertyuiopasdfghjkl;zxcvbnm,./") << trace();
    expect_clean();
}

// The other ten, read from the layer itself. Both Lang keys are one and the
// same key, and so are both Nav keys and both Sys keys.
TEST_F(Qwerty, the_other_ten_positions_are_lang_nav_sys_and_the_thumbs) {
    const uint16_t lang = OSL(vib_layer_number("LANG"));
    const uint16_t nav  = MO(vib_layer_number("NAV"));
    const uint16_t sys  = MO(vib_layer_number("SYS"));
    const uint16_t fn   = MO(vib_layer_number("QFN"));

    const struct {
        const char *q;
        uint16_t    keycode;
    } want[] = {
        {"LangTop", lang}, {"NavTop", nav}, {"Sys", sys}, {"SysRight", sys},
        {"CapsWord", CW_TOGG}, {"Lang", lang}, {"Nav", nav}, {"Fn", fn}, {"Space", KC_SPC}, {"Bspc", KC_BSPC},
    };
    for (const auto &w : want) {
        EXPECT_EQ(vib_keycode_at("QWERTY", at(w.q).c_str()), w.keycode) << w.q;
    }
}

// The Fn layer, read from the layer itself: the table of the design, and the
// ten other positions transparent.
TEST_F(Qwerty, the_fn_layer_is_the_table_of_the_design) {
    const uint16_t want[] = {
        KC_1,    KC_2,    KC_3,    KC_4,    KC_5,       KC_6,    KC_7,    KC_8,    KC_9,    KC_0,
        S(KC_1), S(KC_2), S(KC_3), S(KC_4), S(KC_5),    S(KC_6), S(KC_7), S(KC_8), S(KC_9), S(KC_0),
        KC_ESC,  KC_TAB,  KC_GRV,  KC_MINS, KC_EQL,     KC_LBRC, KC_RBRC, KC_BSLS, KC_QUOT, KC_ENT,
    };
    int i = 0;
    for (const QKey &k : qletters) {
        EXPECT_EQ(vib_keycode_at("QFN", k.position), want[i++]) << k.q;
    }
    for (const QKey &k : qothers) {
        EXPECT_EQ(vib_keycode_at("QFN", k.position), KC_TRNS) << k.q;
    }
}

// Space is the right middle thumb and nothing else is; Backspace erases, and
// held it stays down for the host to repeat.
TEST_F(Qwerty, space_and_backspace) {
    write("ab c");
    hit("Bspc");
    EXPECT_EQ(text(), "ab ") << trace();

    qdown("Bspc", 600);
    EXPECT_EQ(last_report(), "Bspc") << trace();
    qup("Bspc", 300);
    EXPECT_EQ(text(), "ab") << trace();
    expect_clean();
}

// ---------------------------------------------------------------------------
// Fn
// ---------------------------------------------------------------------------

// With Fn held: the digits, the ten marks, and the bottom row.
TEST_F(Qwerty, fn_types_the_digits_the_marks_and_the_bottom_row) {
    qdown("Fn", 300);
    ASSERT_TRUE(vib_layer_on("QFN")) << trace();
    for (const QKey &k : qletters) {
        hit(k.q);
    }
    qup("Fn", 300);

    EXPECT_EQ(text(), "1234567890!@#$%^&*()\t`-=[]\\'\n") << trace();
    EXPECT_EQ(count(KC_ESC), 1) << trace();
    EXPECT_EQ(count(KC_TAB), 1) << trace();
    EXPECT_EQ(count(KC_ENT), 1) << trace();
    expect_clean();
}

// Fn + Z is Escape and Fn + X is Tab, with nothing held along.
TEST_F(Qwerty, fn_z_is_escape_and_fn_x_is_tab) {
    with("Fn", "z");
    with("Fn", "x");

    EXPECT_EQ(chords(), "Esc Tab") << trace();
    expect_clean();
}

// The ten marks of the home row are typed outright: the Shift comes with the
// key and goes with it, and the letter after is small.
TEST_F(Qwerty, the_marks_bring_their_own_shift_and_take_it_away_again) {
    qdown("Fn", 300);
    hit("a");
    EXPECT_EQ(last_report(), "-") << trace();
    hit(";");
    qup("Fn", 300);
    hit("a");

    EXPECT_EQ(chords(), "Shift+1 Shift+0 A") << trace();
    EXPECT_EQ(text(), "!)a") << trace();
    expect_clean();
}

// A hold and nothing else. Tapped, it sends nothing at all -- no key, no
// modifier -- and leaves nothing on; tapped twice, the same.
TEST_F(Qwerty, fn_tapped_sends_nothing_and_latches_nothing) {
    hit("Fn");
    EXPECT_FALSE(vib_layer_on("QFN")) << trace();
    hit("Fn");
    tap(at("Fn"));
    tap(at("Fn"));
    idle_for(300);
    EXPECT_FALSE(vib_layer_on("QFN")) << trace();
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();

    hit("q");
    EXPECT_EQ(text(), "q") << trace();
    expect_clean();
}

// The layer is on from the moment the thumb goes down -- there is no tapping
// term to wait for -- and off the moment it comes up.
TEST_F(Qwerty, fn_is_on_at_once_and_off_at_once) {
    qdown("Fn", 1);
    EXPECT_TRUE(vib_layer_on("QFN")) << trace();
    tap(at("q"));
    qup("Fn", 1);
    EXPECT_FALSE(vib_layer_on("QFN")) << trace();
    tap(at("q"));
    idle_for(300);

    EXPECT_EQ(text(), "1q") << trace();
    EXPECT_EQ(sent(), "keys[1 | - | Q | -] consumer[] mouse[]") << trace();
    expect_clean();
}

// A key that went down under Fn is that key until it comes up, whichever of
// the two is let go first; the next one is QWERTY's again.
TEST_F(Qwerty, a_key_pressed_under_fn_stays_what_it_was_when_fn_goes_first) {
    qdown("Fn", 300);
    qdown("q", 60);
    qup("Fn", 60);
    EXPECT_EQ(last_report(), "1") << trace();
    qdown("w", 60);
    qup("q", 60);
    qup("w", 300);

    EXPECT_EQ(text(), "1w") << trace();
    expect_clean();
}

// The four keys of the extra columns and the five other thumbs are what they
// are without Fn.
TEST_F(Qwerty, under_fn_the_other_ten_positions_are_themselves) {
    qdown("Fn", 300);
    hit("Space");
    hit("q");
    hit("Bspc");
    EXPECT_EQ(typed(), " ") << trace();

    hit("CapsWord");
    qup("Fn", 300);
    write("ab ");
    write("c");
    EXPECT_EQ(typed(), "AB c") << trace();

    for (const char *lang : lang_keys) {
        qdown("Fn", 300);
        hit(lang);
        EXPECT_TRUE(vib_oneshot_layer_armed()) << lang << "\n" << trace();
        qup("Fn", 300);
        hit("y");
        EXPECT_EQ(typed(), "á") << lang << "\n" << trace();
    }

    for (const char *nav : nav_keys) {
        qdown("Fn", 300);
        qdown(nav, 300);
        EXPECT_TRUE(vib_layer_on("NAV")) << nav << "\n" << trace();
        qup(nav, 300);
        EXPECT_FALSE(vib_layer_on("NAV")) << nav << "\n" << trace();
        qup("Fn", 300);
    }

    for (const char *sys : sys_keys) {
        qdown("Fn", 300);
        qdown(sys, 300);
        EXPECT_TRUE(vib_layer_on("SYS")) << sys << "\n" << trace();
        qup(sys, 300);
        qup("Fn", 300);
    }
    expect_clean();
}

// Enter is Fn + slash and nothing else. Every one of the forty positions is
// tapped plain, under Fn and under each Nav key, and one Enter comes out.
TEST_F(Qwerty, enter_is_fn_and_slash_and_nowhere_else) {
    int enters = 0;
    for (const char *hold : {"", "Fn", "Nav", "NavTop"}) {
        for (const QKey &k : qletters) {
            vib_reset();
            vib_default_layer("QWERTY");
            forget();
            if (hold[0] != '\0') qdown(hold, 300);
            hit(k.q);
            if (hold[0] != '\0') qup(hold, 300);
            if (count(KC_ENT) > 0) {
                enters++;
                EXPECT_EQ(std::string(hold) + "+" + k.q, "Fn+/") << trace();
            }
        }
    }
    EXPECT_EQ(enters, 1);
    vib_reset();
    host_reset();  // the sweep sent Nav's Ctrl+Backspace into an empty line
}

// ---------------------------------------------------------------------------
// The right inner thumb, by what is on when it goes down
// ---------------------------------------------------------------------------

// Plain QWERTY: Fn. (The tests above.) With either Nav key held: QMK's Alt
// Repeat, as before, and Fn does not come on. Nav + N is still the separate
// Reverse Repeat with its own memory: after a Left it sends a Right, and Alt
// Repeat, asked next, answers the same Left with a Right of its own.
TEST_F(Qwerty, with_either_nav_key_held_the_thumb_is_alt_repeat) {
    for (const char *nav : nav_keys) {
        forget();
        qdown(nav, 300);
        hit("j");
        hit("n");
        qdown("Fn", 60);
        EXPECT_FALSE(vib_layer_on("QFN")) << nav << "\n" << trace();
        qup("Fn", 300);
        qup(nav, 300);

        EXPECT_EQ(chords(), "Left Right Right") << nav << "\n" << trace();
        expect_clean();
    }
}

// Nav first, thumb second, and then either one let go first. Nothing is left
// on or down, and the next press of the thumb is Fn.
TEST_F(Qwerty, nav_then_the_thumb_in_both_release_orders) {
    for (const char *nav : nav_keys) {
        for (const bool nav_first : {true, false}) {
            forget();
            qdown(nav, 300);
            hit("j");
            qdown("Fn", 100);
            if (nav_first) {
                qup(nav, 100);
                qup("Fn", 300);
            } else {
                qup("Fn", 100);
                qup(nav, 300);
            }
            EXPECT_EQ(chords(), "Left Right") << nav << nav_first << "\n" << trace();
            expect_clean();

            with("Fn", "q");
            EXPECT_EQ(typed(), "1") << nav << nav_first << "\n" << trace();
            expect_clean();
        }
    }
}

// Thumb first, Nav second: both layers are on and Fn, the higher one, has all
// thirty letter keys. With Fn let go first the keys are Nav's; with Nav let
// go first they are Fn's still.
TEST_F(Qwerty, fn_then_nav_the_keys_are_fn_in_both_release_orders) {
    for (const char *nav : nav_keys) {
        forget();
        qdown("Fn", 300);
        qdown(nav, 300);
        hit("j");
        qup("Fn", 300);
        hit("j");
        qup(nav, 300);
        hit("j");
        EXPECT_EQ(chords(), "Shift+7 Left J") << nav << "\n" << trace();
        expect_clean();

        forget();
        qdown("Fn", 300);
        qdown(nav, 300);
        qup(nav, 300);
        hit("j");
        qup("Fn", 300);
        EXPECT_EQ(chords(), "Shift+7") << nav << "\n" << trace();
        expect_clean();
    }
}

// Lang ranks above Fn: with Fn held and Lang tapped, the next key is Lang's.
TEST_F(Qwerty, lang_ranks_above_fn) {
    qdown("Fn", 300);
    hit("Lang");
    hit("y");
    hit("y");
    qup("Fn", 300);

    EXPECT_EQ(text(), "á6") << trace();
    expect_clean();
}

// Sys ranks above Fn: with both held the keys are Sys's.
TEST_F(Qwerty, sys_ranks_above_fn) {
    for (const char *sys : sys_keys) {
        forget();
        qdown("Fn", 300);
        qdown(sys, 300);
        hit("a");
        qup(sys, 300);
        hit("a");
        qup("Fn", 300);

        EXPECT_EQ(extras(), "Mute | -") << sys << "\n" << trace();
        EXPECT_EQ(chords(), "Shift+1") << sys << "\n" << trace();
        expect_clean();
    }
}

// Mouse ranks above Fn: switched on with the thumb already holding Fn, the
// right hand is the pointer, and the left hand is still Fn's.
TEST_F(Qwerty, mouse_ranks_above_fn) {
    qdown("Fn", 300);
    with("Sys", "t");
    ASSERT_TRUE(vib_layer_on("MOUSE")) << trace();
    hit("j");
    hit("q");
    qup("Fn", 300);
    hit("t");

    EXPECT_EQ(mouse(), "Left") << trace();
    EXPECT_EQ(chords(), "1") << trace();
    expect_clean();
}

// ---------------------------------------------------------------------------
// With Mouse on
// ---------------------------------------------------------------------------

// Sys + T switches Mouse on from either Sys key, T alone leaves it.
TEST_F(Qwerty, sys_and_t_enters_mouse_and_t_alone_leaves_it) {
    for (const char *sys : sys_keys) {
        forget();
        with(sys, "t");
        EXPECT_TRUE(vib_layer_on("MOUSE")) << sys << "\n" << trace();
        hit("j");
        hit("t");
        EXPECT_FALSE(vib_layer_on("MOUSE")) << sys << "\n" << trace();
        hit("t");

        EXPECT_EQ(mouse(), "Left") << sys << "\n" << trace();
        EXPECT_EQ(chords(), "T") << sys << "\n" << trace();
        expect_clean();
    }
}

// With Mouse on the thumb is the precision thumb: Fn does not come on, the
// step is 1, and nothing is sent by the thumb itself.
TEST_F(Qwerty, with_mouse_on_the_thumb_is_precise_and_not_fn) {
    mouse_on();
    qdown("Fn", 300);
    EXPECT_FALSE(vib_layer_on("QFN")) << trace();
    EXPECT_EQ(mk_max_speed, 0) << trace();
    qdown("l", 100);
    qup("l", 100);
    qup("Fn", 300);

    EXPECT_EQ(steps('x'), "1 1 1 1 1 1") << trace();
    EXPECT_EQ(reports(), "") << trace();
    mouse_off();
    expect_clean();
}

// The same with a Nav key held as well: Mouse is the higher layer, so the
// thumb is precise and not Alt Repeat.
TEST_F(Qwerty, with_mouse_on_over_nav_the_thumb_is_precise_and_not_alt_repeat) {
    for (const char *nav : nav_keys) {
        with("Nav", "j");  // a Left for Alt Repeat to answer, if it were reached
        mouse_on();
        qdown(nav, 300);
        ASSERT_TRUE(vib_layer_on("NAV")) << nav << "\n" << trace();
        qdown("Fn", 300);
        EXPECT_EQ(mk_max_speed, 0) << nav << "\n" << trace();
        EXPECT_FALSE(vib_layer_on("QFN")) << nav << "\n" << trace();
        qup("Fn", 300);
        qup(nav, 300);

        EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << nav << "\n" << trace();
        mouse_off();
        expect_clean();
    }
}

// Mouse left with the thumb still down: the thumb that comes up is still the
// precision thumb and puts the speed back. The next press follows the map
// beneath, which is Fn.
TEST_F(Qwerty, after_the_exit_and_the_release_the_next_press_is_fn) {
    mouse_on();
    qdown("Fn", 300);
    hit("t");
    ASSERT_FALSE(vib_layer_on("MOUSE")) << trace();
    EXPECT_FALSE(vib_layer_on("QFN")) << trace();
    hit("q");  // the thumb is still down, and it is not Fn
    qup("Fn", 300);
    expect_clean();

    with("Fn", "q");
    EXPECT_EQ(text(), "q1") << trace();
    EXPECT_EQ(count(KC_F24), 0) << trace();
    expect_clean();
}

// The exit while precision is held and a drag is under way: the left button
// held on the pinky key, the pointer moving. T leaves; the button is still
// down until its key comes up, then nothing is: no button, no layer, no
// modifier, no F24, no stray text.
TEST_F(Qwerty, leaving_mouse_while_holding_precision_and_dragging) {
    for (const bool thumb_first : {true, false}) {
        mouse_on();
        qdown("Fn", 300);
        qdown(";", 100);
        qdown("l", 100);
        qup("l", 100);
        EXPECT_EQ(last_mouse(), "Button1") << trace();

        hit("t");
        ASSERT_FALSE(vib_layer_on("MOUSE")) << trace();
        EXPECT_EQ(last_mouse(), "Button1") << "the exit dropped the drag\n" << trace();

        if (thumb_first) {
            qup("Fn", 100);
            qup(";", 300);
        } else {
            qup(";", 100);
            qup("Fn", 300);
        }
        EXPECT_EQ(buttons(), "Button1 | -") << thumb_first << "\n" << trace();
        EXPECT_EQ(reports(), "") << thumb_first << "\n" << trace();
        EXPECT_EQ(count(KC_F24), 0) << trace();
        expect_clean();

        // And the keys are QWERTY's and Fn's again.
        hit(";");
        with("Fn", ";");
        EXPECT_EQ(typed(), ";)") << thumb_first << "\n" << trace();
        expect_clean();
    }
}

// ---------------------------------------------------------------------------
// What stays Vibranium's
// ---------------------------------------------------------------------------

// Nav held until it has long settled, then R: a paste, as R always was on
// QWERTY's Nav. Mouse does not come on.
TEST_F(Qwerty, nav_and_r_still_pastes_and_opens_no_mouse) {
    for (const char *nav : nav_keys) {
        forget();
        qdown(nav, 600);
        tap(at("r"));
        qup(nav, 300);

        EXPECT_EQ(chords(), "Shift+Ins") << nav << "\n" << trace();
        EXPECT_FALSE(vib_layer_on("MOUSE")) << nav << "\n" << trace();
        expect_clean();
    }
}

// Neither thumb held with the left middle one -- where Arcane is on Vibranium
// -- locks Sys.
TEST_F(Qwerty, there_is_no_sys_lock) {
    for (const char *hold : {"Space", "Fn"}) {
        qdown(hold, 600);
        hit("Lang");
        qup(hold, 300);
        EXPECT_FALSE(vib_layer_on("SYS")) << hold << "\n" << trace();
        hit("q");  // spends the Lang that was tapped
        expect_clean();
    }
    EXPECT_EQ(extras(), "") << trace();
}

// ---------------------------------------------------------------------------
// Lang
// ---------------------------------------------------------------------------

struct LangChar {
    const char *q;
    const char *out;
};

// The 22 characters, where the design's table has them.
const LangChar lang_chars[] = {
    {"e", "ñ"}, {"r", "ç"}, {"t", "ß"},      {"y", "á"}, {"u", "é"}, {"i", "í"}, {"o", "ó"}, {"p", "ú"},
    {"d", "¿"}, {"f", "·"}, {"g", "€"},      {"h", "à"}, {"j", "è"}, {"k", "ì"}, {"l", "ò"}, {";", "ù"},
    {"c", "¡"},                              {"n", "ä"}, {"m", "ë"}, {",", "ï"}, {".", "ö"}, {"/", "ü"},
};

// The eight positions Lang leaves alone type their own letter.
const char *const lang_open[] = {"q", "w", "a", "s", "z", "x", "v", "b"};

// Either Lang key, tapped and let go; one key; and the key after that is
// plain QWERTY again.
TEST_F(Qwerty, both_lang_keys_give_the_22_characters_once_each) {
    EXPECT_EQ(sizeof lang_chars / sizeof lang_chars[0], 22u);
    for (const char *lang : lang_keys) {
        for (const LangChar &c : lang_chars) {
            hit(lang);
            EXPECT_TRUE(vib_oneshot_layer_armed()) << lang << "\n" << trace();
            hit(c.q);
            EXPECT_FALSE(vib_oneshot_layer_armed()) << lang << " " << c.q << "\n" << trace();
            hit("q");
            EXPECT_EQ(typed(), std::string(c.out) + "q") << lang << " + " << c.q << "\n" << trace();
        }
    }
    expect_clean();
}

// On a position Lang leaves alone the key is itself, and the Lang is spent.
TEST_F(Qwerty, lang_then_a_key_it_leaves_alone_types_that_key_and_is_spent) {
    for (const char *lang : lang_keys) {
        for (const char *q : lang_open) {
            hit(lang);
            hit(q);
            EXPECT_FALSE(vib_oneshot_layer_armed()) << lang << " " << q << "\n" << trace();
            hit("y");
            EXPECT_EQ(typed(), std::string(q) + "y") << lang << " + " << q << "\n" << trace();
        }
    }
    expect_clean();
}

// The slash position four ways, three of them here: a slash, an Enter under
// Fn, and u with diaeresis after Lang. (The question mark needs a Shift:
// test_qwerty_holds.cpp.)
TEST_F(Qwerty, the_slash_position_is_slash_enter_and_u_diaeresis) {
    hit("/");
    with("Fn", "/");
    hit("Lang");
    hit("/");

    EXPECT_EQ(text(), "/\nü") << trace();
    expect_clean();
}

// Three words of the design, typed at an ordinary pace with a Lang key
// tapped before the special character: what reaches the host as text...
TEST_F(Qwerty, the_words_of_the_design_as_text) {
    const struct {
        std::vector<std::string> parts;  // typed with a Lang tap between the parts
        const char              *text;
    } words[] = {
        {{"ma", "eana"}, "mañana"},
        {{"q", "/esti", "o"}, "qüestió"},
        {{"col", "flegi"}, "col·legi"},
    };
    for (const char *lang : lang_keys) {
        for (const auto &word : words) {
            for (size_t i = 0; i < word.parts.size(); i++) {
                if (i > 0) tap(at(lang));
                write(word.parts[i]);
            }
            EXPECT_EQ(typed(), word.text) << lang << "\n" << trace();
            expect_clean();
        }
    }
}

// ...and the same three as the keys that are sent for them. Each special
// character is one Compose sequence of three keys.
TEST_F(Qwerty, the_words_of_the_design_as_the_keys_sent) {
    write("ma");
    tap(at("Lang"));
    write("eana");
    EXPECT_EQ(chords(), "M A Compose Shift+KC_GRV N A N A") << trace();

    forget();
    write("q");
    tap(at("Lang"));
    write("/esti");
    tap(at("Lang"));
    write("o");
    EXPECT_EQ(chords(), "Q Compose Shift+' U E S T I Compose ' O") << trace();

    forget();
    write("col");
    tap(at("Lang"));
    write("flegi");
    EXPECT_EQ(chords(), "C O L Compose . Minus L E G I") << trace();
    expect_clean();
}

// A Lang key held is the layer for as long as it is down.
TEST_F(Qwerty, a_lang_key_held_is_the_layer_while_it_is_held) {
    for (const char *lang : lang_keys) {
        qdown(lang, 300);
        hit("y");
        hit("u");
        qup(lang, 300);
        hit("y");
        EXPECT_EQ(typed(), "áéy") << lang << "\n" << trace();
        expect_clean();
    }
}

// Two Lang keys make no second Lang. One tapped after the other, or the same
// one twice, is one Lang waiting: one character, and then QWERTY. It waits
// for as long as it takes; there is no timeout.
TEST_F(Qwerty, a_second_tap_of_lang_changes_nothing) {
    for (const char *first : lang_keys) {
        for (const char *second : lang_keys) {
            hit(first);
            hit(second);
            EXPECT_TRUE(vib_oneshot_layer_armed()) << first << " " << second << "\n" << trace();
            idle_for(6000);
            write("yy");
            EXPECT_EQ(typed(), "áy") << first << " " << second << "\n" << trace();
            expect_clean();
        }
    }
}

// A Lang that is waiting is spent by the next key whatever that key is: a
// layer held instead of a character takes it away, and the key after is that
// layer's. Space is a space, and Caps Word is Caps Word.
TEST_F(Qwerty, a_waiting_lang_is_spent_by_the_next_key_whatever_it_is) {
    for (const char *lang : lang_keys) {
        hit(lang);
        qdown("Fn", 300);
        EXPECT_FALSE(vib_oneshot_layer_armed()) << lang << "\n" << trace();
        hit("y");
        qup("Fn", 300);
        hit("y");
        EXPECT_EQ(typed(), "6y") << lang << "\n" << trace();

        for (const char *nav : nav_keys) {
            forget();
            hit(lang);
            qdown(nav, 300);
            hit("j");
            qup(nav, 300);
            hit("y");
            EXPECT_EQ(chords(), "Left Y") << lang << " " << nav << "\n" << trace();
            host_reset();
        }

        hit(lang);
        hit("Space");
        hit("y");
        EXPECT_EQ(typed(), " y") << lang << "\n" << trace();

        hit(lang);
        hit("CapsWord");
        write("y y");
        EXPECT_EQ(typed(), "Y y") << lang << "\n" << trace();
        expect_clean();
    }
}

// Caps Word gives the capital of a Lang character, as it does on Vibranium.
TEST_F(Qwerty, caps_word_capitalises_a_lang_character) {
    hit("CapsWord");
    write("e");
    tap(at("Lang"));
    write("eu");
    write(" e");

    EXPECT_EQ(text(), "EÑU e") << trace();
    expect_clean();
}

// ---------------------------------------------------------------------------
// Nav
// ---------------------------------------------------------------------------

// Both Nav keys open the same layer; a few of its keys by their QWERTY
// positions. (test_nav.cpp has the layer itself.)
TEST_F(Qwerty, both_nav_keys_open_nav) {
    for (const char *nav : nav_keys) {
        forget();
        qdown(nav, 300);
        for (const char *q : {"j", "k", "i", "l", "g", "e", "r", ";"}) {
            hit(q);
        }
        qup(nav, 300);

        EXPECT_EQ(chords(), "Left Down Up Right Tab Ctrl+Ins Shift+Ins Del") << nav << "\n" << trace();
        expect_clean();
    }
}

// Nav + Z is the window switcher from either Nav key: Alt down with a Tab, G
// steps on and B steps back with the Alt still down, and the Alt comes up
// when Nav does. Afterwards neither Alt Repeat nor Reverse has anything.
TEST_F(Qwerty, nav_and_z_is_the_window_switcher) {
    for (const char *nav : nav_keys) {
        forget();
        qdown(nav, 300);
        hit("z");
        hit("g");
        hit("b");
        EXPECT_EQ(last_report(), "Alt") << nav << "\n" << trace();
        qup(nav, 300);
        EXPECT_EQ(chords(), "Alt+Tab Alt+Tab Shift+Alt+Tab") << nav << "\n" << trace();
        expect_clean();

        forget();
        qdown(nav, 300);
        hit("Fn");
        hit("n");
        qup(nav, 300);
        EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << nav << "\n" << trace();
        expect_clean();
    }
}

// ---------------------------------------------------------------------------
// Recovery, and what a power cycle keeps
// ---------------------------------------------------------------------------

// Either Sys key with E -- the M of Vibranium -- goes back to Vibranium, and
// with R -- its G -- selects QWERTY. The switch is made when the key comes up.
TEST_F(Qwerty, sys_and_e_is_vibranium_and_sys_and_r_is_qwerty) {
    for (const char *sys : sys_keys) {
        with(sys, "e");
        EXPECT_TRUE(vib_default_layer_is("BASE")) << sys << "\n" << trace();
        settled("x");
        with(sys, "r");
        EXPECT_TRUE(vib_default_layer_is("QWERTY")) << sys << "\n" << trace();
        hit("q");
        EXPECT_EQ(typed(), "xq") << sys << "\n" << trace();
        expect_clean();
    }
    with("Sys", "e");  // leaves the stored default as it found it
}

// The same from the states a guest can get stuck in, Mouse apart: a Nav key
// held, Fn held, a Lang waiting, Caps Word on.
TEST_F(Qwerty, sys_and_e_is_vibranium_from_every_state_but_mouse) {
    for (const char *hold : {"Nav", "NavTop", "Fn"}) {
        vib_default_layer("QWERTY");
        qdown(hold, 300);
        with("Sys", "e");
        qup(hold, 300);
        EXPECT_TRUE(vib_default_layer_is("BASE")) << hold << "\n" << trace();
    }
    for (const char *first : {"Lang", "LangTop", "CapsWord"}) {
        vib_default_layer("QWERTY");
        hit(first);
        with("Sys", "e");
        EXPECT_TRUE(vib_default_layer_is("BASE")) << first << "\n" << trace();
        settled("x");
        idle_for(300);
        EXPECT_EQ(typed(), "x") << first << "\n" << trace();
    }
    expect_clean();
}

// The choice is stored, and it is what the keyboard starts with after it has
// been unplugged: in each direction.
TEST_F(Qwerty, the_default_layer_outlives_a_power_cycle_in_each_direction) {
    with("Sys", "r");
    vib_power_cycle();
    EXPECT_TRUE(vib_default_layer_is("QWERTY")) << trace();
    hit("q");
    with("Fn", "q");
    EXPECT_EQ(typed(), "q1") << trace();

    with("SysRight", "e");
    vib_power_cycle();
    EXPECT_TRUE(vib_default_layer_is("BASE")) << trace();
    settled("x");
    EXPECT_EQ(typed(), "x") << trace();
    expect_at_rest();
}

// Boot is on both top extra keys with a Sys key held, as on Vibranium, and
// not without one: there they are Lang and Nav, also under Fn.
TEST_F(Qwerty, boot_is_on_both_top_extras_with_a_sys_key_held_and_only_then) {
    hit("LangTop");
    hit("q");
    hit("NavTop");
    qdown("Fn", 300);
    hit("NavTop");
    hit("LangTop");
    qup("Fn", 300);
    hit("q");
    EXPECT_EQ(boots(), 0) << trace();

    qdown("Sys", 300);
    hit("LangTop");
    EXPECT_EQ(boots(), 1) << trace();
    hit("NavTop");
    EXPECT_EQ(boots(), 2) << trace();
    qup("Sys", 300);
    expect_clean();
}

// ---------------------------------------------------------------------------
// The layers by number
// ---------------------------------------------------------------------------

// The two default layers are 0 and 1, below everything that is held or
// toggled. Fn is above Nav and below Lang, Sys and Mouse, and the layer state
// has a bit for the highest of them.
TEST_F(Qwerty, the_layers_are_ranked_as_the_design_asks) {
    EXPECT_EQ(vib_layer_number("BASE"), 0);
    EXPECT_EQ(vib_layer_number("QWERTY"), 1);
    for (const char *layer : {"NAV", "SYM", "NUM", "QFN", "LANG", "SYS", "MOUSE"}) {
        EXPECT_GT(vib_layer_number(layer), 1) << layer;
    }
    EXPECT_GT(vib_layer_number("QFN"), vib_layer_number("NAV"));
    EXPECT_LT(vib_layer_number("QFN"), vib_layer_number("LANG"));
    EXPECT_LT(vib_layer_number("QFN"), vib_layer_number("SYS"));
    EXPECT_LT(vib_layer_number("QFN"), vib_layer_number("MOUSE"));
    EXPECT_GT(sizeof(layer_state_t) * 8, static_cast<size_t>(vib_layer_number("MOUSE")));
    EXPECT_EQ(keymap_layer_count(), 9);
}

// ---------------------------------------------------------------------------
// Repeat across a change of default layer
// ---------------------------------------------------------------------------

// Vibranium's Repeat has nothing after the default layer was changed, there
// and back: selecting a default layer is an action, and Repeat never reaches
// back past one. A letter, and a movement made on QWERTY's Nav.
TEST_F(Qwerty, vibraniums_repeat_is_blank_after_a_change_of_default_layer) {
    vib_default_layer("BASE");
    settled("x");
    with("Sys", "r");
    EXPECT_EQ(vib_repeat_key(), KC_NO) << trace();
    hit("w");
    with("Sys", "e");
    EXPECT_EQ(vib_repeat_key(), KC_NO) << trace();

    forget();
    repeat();
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();

    with("Sys", "r");
    with("Nav", "j");
    ASSERT_EQ(vib_repeat_key(), KC_LEFT) << trace();
    with("Sys", "e");
    forget();
    repeat();
    under("Repeat", "More");  // Vibranium's Reverse
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    expect_at_rest();
}

// Alt Repeat keeps QMK's own history, and that has nothing to answer after
// the change either: to QMK the key that selects a default layer is a key
// like any other, the last one pressed, and it has no opposite. A movement
// made on Vibranium is not answered on QWERTY afterwards.
TEST_F(Qwerty, alt_repeat_has_nothing_after_a_change_of_default_layer) {
    vib_default_layer("BASE");
    under("Repeat", "a");  // Vibranium's Nav + Left
    ASSERT_EQ(vib_qmk_last_key(), KC_LEFT) << trace();
    with("Sys", "r");
    ASSERT_TRUE(vib_default_layer_is("QWERTY")) << trace();
    EXPECT_NE(vib_qmk_last_key(), KC_LEFT) << trace();

    forget();
    with("Nav", "Fn");
    EXPECT_EQ(sent(), "keys[] consumer[] mouse[]") << trace();
    expect_clean();
    with("Sys", "e");
}

}  // namespace
