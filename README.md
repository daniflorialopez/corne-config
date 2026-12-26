# Vibranium-f — Corne rev4.1 mini

A QMK keymap for `crkbd/rev4_1/mini` (40 keys), built on a Hands Down
Vibranium-f base with three adaptive keys — Magic, More and Arcane — and a
family of same-finger vertical chords.

```bash
qmk compile -kb crkbd/rev4_1/mini -km vibranium_f
```

Getting the result onto the keyboard is under [Flashing](#flashing).

**Open `layers.html` for a drawn diagram of all eight layers.** It is a single
self-contained file — no CDN, no fonts, no build step — so it works offline and
can be sent to anyone. The ASCII art in this file and in `keymap.c` covers only
the two layers worth memorising.

## The constraint

The left hand has chronic tendonitis. That is the axis every decision is scored
against, and it is why several choices look strange out of context:

- Load on the left hand is worth paying motion cost to remove. Load on the
  right hand is not, because the right hand is fine.
- Anything that can misfire is worse than anything that is merely slow. A
  mistimed hold that emits the wrong character costs more than a wasted
  keystroke, so timing-sensitive features were removed rather than tuned.
- Two ways to type the same letter is a feature, not redundancy, as long as one
  of the two is healthier.

Until the v20.4 redesign the adaptive rules were chosen by measuring an English,
Spanish and Catalan corpus through a model of this specific layout. They are now
chosen the other way round: by rehearsing the movements by hand, one word at a
time, and writing the agreed ones up as a design brief with a text checker.
Nothing in the current table has been scored against the corpus, and the model's
objections to some of it are kept [below](#what-the-corpus-model-said) rather
than deleted.

## Layers

```c
enum layers { _BASE, _QWERTY, _NAV, _SYM, _NUM, _LANG, _SYS, _MOUSE };
```

The two default layers must stay first. A default layer is looked up at its bit
position, so a high default layer shadows every layer beneath it — putting
`_QWERTY` last is what broke layer switching once already.

| Layer | Reached by | Purpose |
|---|---|---|
| `_BASE` | default | Vibranium-f typing layer |
| `_QWERTY` | Sys → QWERTY (persistent) | Rescue layer for guests and scancode-reading software |
| `_NAV` | hold Repeat, right inner thumb | Arrows, editing, tab and window motion |
| `_SYM` | hold Space, right middle thumb | Symbols and programming punctuation |
| `_NUM` | hold R (left inner thumb) **or** hold O | Numbers and F1–F15 |
| `_LANG` | tap Lang, left extra column top | One-shot Compose layer; explicit fallback to Arcane |
| `_SYS` | hold Sys, either extra column home | Media, brightness, boot, layer switching |
| `_MOUSE` | toggled from Sys | Pointer fallback |

## Base layer

```text
  X W M G J   ||   Enter   Esc    ./     ,?    '"
  S C N T K   ||   Magic    A      E      I     H
  F P L D V   ||   More     U    O/Num    Y     B

  extra cols   Lang / Sys        ||   Tab / Sys
  thumbs       CapsWord Arcane R/Num  ||  Repeat/Nav Space/Sym Bspc
```

Note `h` is on the **right** pinky home key, not the left.

The only `r` is the left inner thumb, as `LT(_NUM, KC_R)`. The right index-inner
bottom key held a second one for a while; it shared a finger with `a`, and `ar`
and `ra` are common. That key is now More.

### Home-row mods

| Left | Hold | | Right | Hold |
|---|---|---|---|---|
| `S` | Alt | | `A` | Shift |
| `C` | Ctrl | | `E` | Gui |
| `N` | Gui | | `I` | Ctrl |
| `T` | Shift | | `H` | Alt |

Chordal Hold plus Flow Tap keep these out of the way during fast same-hand runs.
These are the **only** mod-taps left: every subhome layer-tap on a letter was
removed, because a mistimed hold on a letter is the misfire that costs most. The
sole survivor is `O` for `_NUM`, kept so the right hand can reach numbers while
the left hand is on the F-keys.

## Chords

All chords are tap-only (`get_combo_must_tap` returns true), so holding the keys
still gives you the underlying mods and layers.

**Six same-finger vertical chords** on the right hand. One finger physically
cannot roll vertically at typing speed, so no ordinary letter sequence can
produce them — this is the structural reason they are safe where the old
horizontal digraph combos were not. Each is an *alternate* home for a left-hand
letter that is expensive to reach; the base key still works normally.

| Press together | Gives | Finger |
|---|---|---|
| `Esc` + `A` | `k` | right index, top + home |
| `A` + `U` | `f` | right index, home + bottom |
| `./` + `E` | `x` | right middle, top + home |
| `E` + `O` | `v` | right middle, home + bottom |
| `,?` + `I` | `j` | right ring, top + home |
| `I` + `Y` | `s` | right ring, home + bottom |

`x` sits on the middle finger rather than the index on purpose. `Esc` then `a`
is one of the most common sequences in vim — leave insert mode, append — which
makes the index chord the likeliest of the six to be struck by accident, so its
payload has to be harmless. `k` only moves the cursor up; `x` would delete a
character. `x` therefore lives on the middle-finger pair, whose sequence (`.`
then `e`) is one you essentially never type.

Rule of thumb for when to use one: **chord when the letter before it was on the
left hand.** After a right-hand vowel the plain key always wins — `use` and `usa`
are already perfect alternation, and chording makes them same-hand.

**Two horizontal chords** on the left hand, between the index and inner columns:

| Press together | Gives |
|---|---|
| `J` + `G` | `z` |
| `T` + `K` | `q` — then Magic for `qu`, More for `que` |

Windows: 45 ms for the vertical six, 55 ms for the left-hand two.

## Adaptive keys — Magic, More, Arcane

Three keys that act on whatever you tapped immediately before them:

| Key | Where |
|---|---|
| Magic (`HD_MAGIC`) | right index-inner, home row |
| More (`HD_MORE`) | right index-inner, bottom row |
| Arcane (`HD_ARCANE`) | left middle thumb |

Tap a key, then one of the three. Each cell is the **complete text you end up
with**. Most rules keep the letter and add to it; the ones marked *for x* replace
it.

| After | Magic | More | Arcane |
|---|---|---|---|
| `t` | `th` | `ts` | `tsch` |
| `c` | `ch` | `ck` | `ç` *for c* |
| `s` | `sh` | `sta` | `ß` *for s* |
| `w` | `wh` | `with` | |
| `g` | `gh` | `mal` *for g* | |
| `j` | | `mil` *for j* | |
| `v` | `ión` *for v* | `sch` *for v* | |
| `p` | `ph` | `pf` | |
| `m` | `mp` | `ment` | `mpl` |
| `n` | `ng` | `ns` | `ñ` *for n* |
| `l` | `ls` | `lf` | `ml` *for l* |
| `h` | `have` | `hat` | `having` |
| `i` | `is` | `ich` | accent cycle |
| `a` | `t` *for a* | | accent cycle |
| `y` | `s` *for y* | | |
| `e` | `es` | `ex` | accent cycle |
| `o` `u` | | | accent cycle |
| `r` | `rs` | | |
| `x` | `xp` | | |
| `d` | `dv` | `cs` *for d* | `der` |
| `k` | `q` *for k* | `nc` *for k* | |
| `Space` | `the` | `of` | `I` |

`a` + Magic and `y` + Magic are a right-hand `t` and `s`: the same letters, one
extra tap, no left hand. A real, tapped Space is never touched — the three Space
rules only add the word after it.

This is section 8 of the v20.4 design brief. The whole table is one array,
`hd_rules[]` in `keymap.c`, one line per rule; `layers.html` is drawn from it.

### One more press

What a rule types is finished: its letters never start another rule. These are
the only exceptions — a second press, straight after the first, that extends or
rewrites that exact output. The first result appears at once and stays if
nothing follows.

| Type | You get | Then | You get |
|---|---|---|---|
| `k` Magic, or the `T+K` chord | `q` | Magic | `qu` |
| | | More | `que` |
| `n` Magic | `ng` | Magic | `n't` |
| `n` More | `ns` | More | `nl` |
| `i` Magic | `is` | Magic | `ish` |
| `l` Magic | `ls` | Magic | `lg` |
| | | More | `lm` |
| `l` More | `lf` | More | `lves` |
| `g` Magic | `gh` | Magic | `gl` |
| `p` Magic | `ph` | More | `pment` |
| `t` More | `ts` | More | `tzt` |
| `d` Arcane | `der` | Magic | `ders` |

### The four rules it runs on

The engine keeps one piece of state: what the next adaptive press may act on.
That is a **starter** (a key you physically tapped the instant before), a
**continuation** (one of the rows above), or nothing.

1. **Only a physical tap arms a starter.** A key resolved as a *hold* types
   nothing and arms nothing — QMK delivers that press with `tap.count == 0`. A
   chord's output is a letter nobody pressed and arms nothing, so `E+O` gives
   `v` and Magic leaves it alone; the single exception is the `q` of `T+K`. A
   key pressed under Ctrl, Alt or Gui is a command, not text: `Ctrl+V`, release,
   Magic must not backspace into what was just pasted.
2. **Generated text is terminal.** The `s` of `ts` cannot become `sh`, the `h` of
   `tsch` cannot become `have`, an accented vowel cannot take `es`. The only way
   on is a continuation the rule names itself.
3. **Every other press closes the context** — a letter, punctuation, Space,
   Repeat, Backspace, an arrow, a layer key, any modifier, even if released
   again before the request. So an adaptive key only ever acts on the keystroke
   directly before it, and a stale Backspace is impossible. A press that has no
   rule closes it too: `d` Arcane More Magic is `der`, not `ders`. Releases
   never count, and neither does a pause.

   Shift is deliberately no exception. When QMK resolves a home-row `T` or `A`
   as a hold although a tap was meant, the letter *before* it would otherwise
   stay armed, and the adaptive key rolled inside that hold would rewrite it —
   `b a` + `T`-as-Shift + Magic gave `bT`. Closing turns that misfire into
   nothing at all. A Shift held from *before* the starter is unaffected and can
   be let go at any point.
4. **No timers.** The previous engine kept a 220 ms "pending" window for
   tap-hold keys, and whether a second Magic worked depended on how fast the
   pair was typed. It is gone. QMK delivers key records in order, and a tap-hold
   only once it is resolved, so by the time an adaptive key is processed its
   starter has already been delivered.

That last point settles one thing the brief leaves open. It asks for a starter
that is still pending to be replaced directly, and one already sent to be
erased first. In QMK the first case does not exist: the starter has always
reached the host. Every replacement is therefore **one Backspace with no
modifiers, then the text** (`hd_tap_bspc_unmodded()` — a held Ctrl would make it
delete a whole word).

**Case.** Shift on the starter capitalises the first letter of a replacement
(`Shift+V` Magic → `Ión`), whether Shift is released first or held through the
request. Text added after a starter is lowercase. Caps Word capitalises all of
it and stays on. Everything is typed with no modifiers held and the modifiers
are put back afterwards.

**Shift between taps, exactly.**

| Shift is… | Result |
|---|---|
| down when the starter is pressed, released before the adaptive key | case kept: `Shift+K` Magic Magic → `Qu` |
| down when the starter is pressed, held through the adaptive key | the same, and the next letter is lowercase |
| pressed after the starter, before the adaptive key | context closed; the adaptive key does nothing |
| pressed between the two presses of a continuation | context closed; the first result stays (`k` Magic, Shift, Magic → `q`) |
| pressed in the middle of an accent cycle | the cycle ends; the accent on screen stays |

Toggling Caps Word between taps closes the context the same way. Caps Word that
was already on when the starter was typed capitalises the whole output and
stays on.

**Caps Word needs explicit handling.** Its shift is a *weak* mod, and
`quantum/action.c` clears weak mods on every press before the `process_record`
chain — then `return false` skips `process_caps_word`, so nothing re-adds it.
Any path that emits a letter must consult `is_caps_word_on()` itself.
`hd_compose_send()` must additionally *clear* weak mods: a leaked shift turned
`Compose , c` into `Compose < C`, which matches nothing, so the sequence aborted
and the already-backspaced trigger was gone.

**Never `return false` from a tap-hold release.** That skips
`process_record_handler`, which is where QMK retires the tap, so the letter
stays registered in the HID report. The tracking at the bottom of
`process_record_user` acts on presses only for this reason.

### The accent cycle

On a vowel, Arcane replaces it with its accented form; each further Arcane moves
to the next mark.

| Type | Once | Twice | Three times |
|---|---|---|---|
| `a` `e` `i` `o` `u` | `á é í ó ú` | `à è ì ò ù` | `ä ë ï ö ü` |

Shift on the vowel gives the capital, and **the case is latched for the whole
cycle**: `A` + Arcane + Arcane + Arcane gives `Á À Ä`, not `Á à ä`. The Shift
that capitalised the vowel is released long before the second press, so the
case cannot be re-derived per press.

`ñ`, `ç` and `ß` have nothing to cycle to; a second Arcane on one of them does
nothing. `_LANG` remains as an explicit one-shot layer with the same
characters, laid out one row per mark.

**Known cost:** Arcane is a left-thumb key. As an accent key alone it pushed
left-thumb share from 4.0% to 6.5% in Spanish and 4.3% to 6.9% in Catalan. It
now also carries six letter rules — `tsch`, `mpl`, `ml`, `having`, `der`, `I` —
and each use is one more left-thumb press that those figures do not include.
Given the tendonitis this is the place the design spends left-hand budget
rather than saving it. Every one of those six has a spelling that avoids the
thumb.

### Code and punctuation

The same keys after a symbol. Symbols count from any layer.

| Type | Gives | | Type | Gives |
|---|---|---|---|---|
| `.` Magic | `./` | | `<` Magic | `<=` |
| `-` Magic | `->` | | `>` Magic | `>=` |
| `/` Magic | `/*` | | `~` Magic | `~/` |
| `*` Magic | `*/` | | `$` Magic | `${}` with the cursor inside |
| `,` Magic | comma + space | | `1` Arcane | `¡` |
| `:` Magic | colon + space | | `?` Arcane | `¿` |
| `!` Magic | `!=` | | `@` Arcane | `€` |
| `.` or `;` Arcane | `·` | | | |

**Period keeps both of its shortcuts.** A fresh physical Period closes whatever
came before it and starts its own action: Magic appends a slash, Arcane replaces
the period with a middle dot, More does nothing. The v20.4 reference model did
not have these two handlers, so six rows of the review material expected
nothing there (`i Magic Period Magic` → `is.`). Those rows were wrong, not the
firmware. `tests/cases/corrections.tsv` records each one, old and new, and the
suite asserts the corrected text.

### What the corpus model said

The measured table this one replaced argued against some of what is now
assigned. The brief overrules it on rehearsal; the measurements are still the
measurements, and these are the first rules to look at if one stops earning its
place.

- **`t` `c` `s` + Magic → `h`.** `h` is on the right pinky, so these remove no
  left-hand work, and the follow-through they force (Magic and `a` share the
  right index; Magic to `e` is a lateral stretch) scored worse than the rest of
  the old table earned.
- **`h` + anything.** Everything after `h` is a right-hand vowel. `have` measured
  −0.02 pp of left-hand load, against −1.78 pp for `e` → `es`.
- **Word briefs after Space.** `of` alternates hands and cost 0.5 typed in full,
  against 1.0 for the round trip through an adaptive key.
- **Second presses.** Pressing the same key twice was costed at a flat +2.0.
- **`e` + Magic → `es`** was adopted against its ratio from the start, for the
  left pinky. Most of its cost is the right middle-to-index-inner reach.

### Changing a rule

Edit `hd_rules[]`, then:

```bash
tests/run.sh             # the brief's checks, against this keymap.c
python3 gen-layers.py    # redraw layers.html
```

## Repeat / Nav

```c
#define REP_NAV LT(_NAV, KC_F24)
```

Tap repeats, hold opens `_NAV`. `_NAV` also carries `QK_AREP` (alt-repeat) on the
right inner thumb, which repeats the last key's complement rather than the key
itself.

Repeat copies **the last character that reached the host, in the case it had**.
After a key you pressed, that is the key with the mods held at the time. After
an adaptive rule it is the rule's last letter — `t` Arcane Repeat is `tschh`,
`Shift+A` Magic Repeat is `TT`. After a Compose character it is that character:
`c` Arcane Repeat is `çç`. Repeat closes the adaptive context like any other
key.

Repeat is a private implementation (`hd_do_repeat`), not QMK's built-in, because
calling `tap_code16(QK_REP)` from a custom dual-role key does not reliably work.
`REPEAT_KEY_ENABLE` stays on for `QK_AREP` and
`get_alt_repeat_key_keycode_user`. The tap side of `REP_NAV` must never reach
QMK: letting it through registered `KC_F24` and never released it.

**Priority:** Nav quality beats perfect ultra-fast Repeat edge cases. Do not make
Nav worse to fix a rare Repeat timing issue.

## Timing

```c
TAPPING_TERM    250     PERMISSIVE_HOLD
QUICK_TAP_TERM    0     CHORDAL_HOLD
FLOW_TAP_TERM   150     COMBO_TERM 55 (per-combo overrides)
```

`QUICK_TAP_TERM 0` disables quick tap, so tapping a dual-role key and then
immediately holding it gives the hold action rather than auto-repeating the tap
— without it, `r` followed by a held `R_NUM` sprays `rrrr` instead of opening
`_NUM`. `FLOW_TAP_TERM 150` forces a tap when you are already typing fast, which
is most of what keeps the home-row mods usable.

### The key after an adaptive key

By QMK's default, Flow Tap forces a tap only when the *previous* key was a
letter, Space or one of a few punctuation keys. Magic, More and Arcane are none
of those, so a home-row letter typed straight after one would be decided by the
tapping term and Permissive Hold alone: `t` Magic `e` `n`, with `n` pressed and
released inside `e`, comes out as `th` and Gui+N. That was already true of Magic
before the redesign; the redesign makes the sequence far more common.

**So the three adaptive keys count as typing keys here.**
`HD_FLOW_TAP_AFTER_ADAPTIVE` in `config.h` adds one function,
`get_flow_tap_term()`, that lets them count as the preceding typing key. Nothing
else moves:

- `FLOW_TAP_TERM` stays 150 ms; the combo terms stay 55 and 45 ms.
- The key being decided still goes through QMK's own `is_flow_tap_key()`, so
  its hotkey exclusion holds — nothing is flow-tapped while Ctrl, Gui or left
  Alt is down.
- Repeat/Nav is never affected. Its tap side is `F24`, which is not a typing
  key, so a Nav hold straight after an adaptive key works either way.

What it costs is what a letter already costs: a hold *begun* within 150 ms of an
adaptive key is taken for a tap. `tests/qmk` measures both sides through QMK's
own tap-hold code, for all three keys:

| Straight after Magic, within 150 ms | As flashed | Without the switch | Straight after a letter |
|---|---|---|---|
| `e` with `n` rolled inside it | `then` | `th` + Gui+N | `then` |
| `e` held on purpose as Gui, then `n` | `en` | Gui+N | `en` |
| Space held for Sym, then `a` | space, `a` | `(` | space, `a` |
| `R` held for Num, then `a` | `r`, `a` | `4` | `r`, `a` |
| Repeat held for Nav, then `a` | Left | Left | Left |

After 150 ms every hold works either way. `tests/qmk/run.sh` runs every event
test against both builds: the keymap as `config.h` has it, and a comparison
build with the switch taken away.

It was switched on on 23 December 2026 on that synthetic evidence; the keyboard
has still to confirm it. Commenting the line out in `config.h` gives QMK's
default back. If a hold straight after an adaptive key turns out to be wanted
sooner than 150 ms, `get_flow_tap_term()` is where a shorter term for this one
case would go, leaving the 150 ms after letters alone.

## No Calm Mode, and why

Calm Mode was a toggle that silenced some of Magic. It is gone, along with
Boring Mode before it, which disabled Magic wholesale — the left middle thumb
that one occupied became Arcane.

Both guarded a system that cannot misfire. Every adaptive rule here needs an
explicit press of a dedicated key — `Magic`, `More` or `Arcane`: no timers, no
heuristics, no autocorrect. "Turn off the clever stuff" is just "don't press
the clever key."

The scenario that sounds like a case for it — pressing Magic by accident in vim
normal mode and eating a backspace — is the one that kills it. A guard you have
to arm *before* a mistake you did not know you were going to make is not a
guard. It also had no indicator, so the realistic failure was never "I wish I
had turned it on", it was "why has my keyboard stopped completing things?"

The system that genuinely can misfire is **combos**, with their 45 ms window,
and that already has `CM_TOGG` on the Sys layer — one key to the left of where
`CALM` used to sit.

## Accented characters — Compose, not Unicode

Every accented character goes out as a **Compose sequence**: three keycodes,
`Compose` then two ordinary characters, e.g. `Compose ' a` → `á`. That includes
the `ó` inside `v` + Magic → `ión`, which is typed as `i`, `Compose ' o`, `n`.

This replaced QMK's `UNICODE_MODE_LINUX`, which types `Ctrl+Shift+U`, then the
hex codepoint, then `Enter`, and needs an IBus daemon to intercept all of that
and hand back a single character. There is no IBus on this machine — Wayland
under Hyprland with `GTK_IM_MODULE`, `QT_IM_MODULE` and `XMODIFIERS` all unset —
so nothing caught the chord and every app received the raw keystrokes. A
terminal drops Shift when computing the control code, saw a bare `Ctrl+U`, and
ran readline's `unix-line-discard`; that is why the line disappeared. The hex
digits then arrived as literal text.

Compose is resolved by libxkbcommon **inside each client**, so it needs no
daemon and behaves the same in a terminal, a browser and an Electron app.

### The one thing it depends on

The Menu key must be mapped to `Multi_key`, via the `compose:menu` xkb option.
**Without it the firmware is not broken but the output is garbage**: the Menu
keypress does nothing (or opens a context menu, which then eats the rest), and
the two following characters land as literal text — `a` + Arcane gives `'a`.
Pressing Arcane again compounds it, because the cycle issues one backspace per
step while a failed sequence has printed two characters:

```
'a  ->  '`a  ->  '`"a  ->  ...
```

This is set in `~/nixos-config/home/dani/wm/hyprland.nix`, appended to the
option that was already there:

```nix
kb_options = "shift:both_capslock_cancel,compose:menu";
```

To try it before rebuilding:

```bash
hyprctl keyword input:kb_options "shift:both_capslock_cancel,compose:menu"
```

`COMPOSE` also sits on the Sys layer (left index, bottom row) as a literal
Compose key, for characters the firmware does not cover. It replaced `KC_APP`,
which is the same keycode — the context menu is now `Shift+F10`.

### The sequences

| | acute | grave | diaeresis | |
|---|---|---|---|---|
| a e i o u | `Compose ' a` | `` Compose ` a `` | `Compose " a` | Shift on the vowel gives the capital |

| char | sequence | | char | sequence |
|---|---|---|---|---|
| `ñ` | `Compose ~ n` | | `¡` | `Compose ! !` |
| `ç` | `Compose , c` | | `¿` | `Compose ? ?` |
| `ß` | `Compose s s` | | `€` | `Compose c =` |
| `ẞ` | `Compose S S` | | `·` | `Compose . -` |

All of these were taken from the system Compose file rather than from memory,
and they assume the **`us`** base layout — which is group 0 in
`kb_layout=us,es`. Switching to the `es` group breaks them, but it breaks every
symbol key on the board too, so it is not a new problem.

## Testing

Three checks, from the cheapest to the closest to the keyboard. None of them is
the keyboard.

| Command | What goes in | What decides tap, hold and chord |
|---|---|---|
| `tests/run.sh` | resolved events — "this was a tap of T" | nothing; it is given |
| `tests/qmk/run.sh` | raw presses and releases, timed to the millisecond | QMK's own code, at the revision checked out |
| `python3 tests/check-compose.py` | the firmware's Compose sequences | not applicable: a table lookup |

### Resolved events — `tests/run.sh`

```bash
tests/run.sh                        # every case file
tests/run.sh --trace "y Magic a g a Magic"
```

`tests/sim/sim.c` compiles `keymap.c` itself — the same `process_record_user()`
that goes on the board — against a thin QMK stand-in, feeds it key events, and
models what a US-layout host with `compose:menu` would display. Each case runs
as settled taps and as rolled taps (every key released only after the next is
pressed), and cases with a Shift run with it released early and with it held
through the request. A Backspace or Compose key sent with a modifier held, a
Backspace past the start of the text, more than one Backspace for a single
adaptive press, any Backspace on behalf of a key that is not adaptive, or a
modifier left down at the end fails the case whatever the text says.

| File | What it holds |
|---|---|
| `cases/brief-design.tsv` | every text check in the v20.4 design brief |
| `cases/brief-boundaries.tsv` | the boundary cases its route checker generates |
| `cases/brief-routes.tsv` | the 108 review routes of the v20.2 handoff |
| `cases/brief-decisions.tsv` | the twelve extra rows of the v20.4 decisions note |
| `cases/firmware.tsv` | hand-written: stale context, commands, holds, the accent cycle, the code rules |
| `cases/corrections.tsv` | six rows of that material that were wrong: old expectation, corrected one, source |

The four `brief-*` files are the review material as written, repeats included,
and are counted as *unchanged* or *corrected*; `firmware.tsv` is counted as
*additional*. Nothing can be skipped: a line the runner cannot read stops the
run. `tests/extract-cases.py` regenerates the three generated files from a brief
and its checker; the briefs themselves live outside the repository.

### Raw events through QMK — `tests/qmk/run.sh`

`tests/qmk/vibranium_f/` is a test for QMK's own native test framework. It
builds QMK's real `action_tapping.c`, `process_combo.c` and Caps Word for the
host, with this folder's `keymap.c` and `config.h` — the tapping term, Flow Tap,
the combo terms, Permissive Hold and Chordal Hold that get flashed — and drives
the matrix: this position goes down at this millisecond. What comes out is the
stream of HID reports, read through the same host model as the simulator
(`tests/host_model.h`).

This is where the questions the simulator cannot ask are asked: does `e` typed
straight after Magic survive the next key being rolled inside it, what happens
to `T+K` when Magic arrives before the chord is released, does a misread
home-row hold rewrite the letter before it. Tests that pin down behaviour that
is *not wanted* — a misread hold, a dropped chord — say so in a comment, so a
change shows up as a failing test.

### The Compose table — `tests/check-compose.py`

Reads `hd_compose_table[]` from `keymap.c` and looks every sequence up, in both
cases, in the Compose table libxkbcommon loads for the current locale. It reads
two files and sends no input.

### What none of this tests

Synthetic input, in a process, on a model of the host. Switch bounce, the scan
loop under load, the USB stack, the split link, whether the real host delivers
Compose into a given application, whether a hand really rolls the way a test
says it does, and whether any of it is comfortable all need the keyboard.

Both runners need a compiler, and the second needs `make` and QMK's googletest
submodule. On NixOS:

```bash
nix-shell -p gcc gnumake --run "tests/run.sh && tests/qmk/run.sh"
```

## Flashing

The board is an RP2040. In bootloader mode it stops being a keyboard and shows
up as a USB drive labelled `RPI-RP2`; copying a `.uf2` file onto that drive
flashes it. The drive is mounted by hand here, on `/mnt/rpi-rp2`
(`sudo mkdir -p /mnt/rpi-rp2` once, if it is missing).

1. Build. The image is written to `qmk_firmware/.build/`.

   ```bash
   qmk compile -kb crkbd/rev4_1/mini -km vibranium_f
   ```

2. Put the half with the USB cable into bootloader mode: hold Sys on one half
   and tap the top extra-column key of either half, which is `QK_BOOT` on the
   Sys layer. The keyboard stops typing.

   If the keymap is too broken for that, unplug the cable, hold the top outer
   key of that half and plug it back in. That is QMK's bootmagic; it also
   resets the stored settings, such as the default layer.

3. Find the drive. Its name changes from one time to the next, so look it up
   every time instead of reusing the last one.

   ```bash
   lsblk -f                                # the row labelled RPI-RP2, e.g. sdb1
   ```

4. Mount it, check it, copy the image, flush, unmount.

   ```bash
   sudo mount /dev/sdX1 /mnt/rpi-rp2       # the name from lsblk
   ls /mnt/rpi-rp2                         # INDEX.HTM and INFO_UF2.TXT
   sudo cp ~/src/qmk_firmware/.build/crkbd_rev4_1_mini_vibranium_f.uf2 /mnt/rpi-rp2/
   sync
   sudo umount /mnt/rpi-rp2
   ```

   The board restarts into the new firmware by itself once the copy is
   complete, and the drive disappears. The `umount` only clears the mount it
   leaves behind.

The keymap runs on the half the cable is plugged into, so that is the half
that has to be flashed. Both halves take the same image — which side a half is
comes from a pin, not from the firmware — and they are best kept on the same
one: move the cable to the other half and repeat from step 2.

## Tools

- **`layers.html`** — all eight layers drawn in physical column order, with the
  adaptive-key, accent and chord tables. Self-contained; open it in any browser.
  Generated: `python3 gen-layers.py` rewrites it from `keymap.c`, and
  `python3 gen-layers.py --check` exits 1 if it is stale.
- **`check-layers.py`** — prints every layer from `keymap.c` in physical column
  order. The `keymaps[]` arrays interleave the two halves and store the right
  half innermost-first, which is easy to mis-read by eye.
- **`tests/`** — the three checks described under Testing.

## Loose ends

Things that are true right now and might not be intended:

- `SEL_WORD`, `SEL_LINE` and `KILL_LINE` are implemented in
  `process_record_user` but are not on any layer, so they are unreachable.
  `REDO`, `ALT_STAB` and `SELW_L` are defined but unused.
- The plain `q` on `_SYM` (hold Space) is the one `q` that no longer takes
  Magic for `qu`. The brief limits the suffixes to the two text routes, and
  both have them: `k` + Magic and the `T+K` chord in either order give `q`,
  then Magic for `qu` or More for `que`, with Shift giving `Qu` and `Que`. A
  `q` or `k` typed under Ctrl, Alt or Gui arms nothing.
- An accented vowel no longer takes Magic: `e` Arcane Magic used to give `és`
  as a side effect of how history was kept. The brief rules it out.
- The mirrored accents of the design notes (hold a punctuation key, tap a
  left-hand letter) are not implemented. The brief keeps them separate.
