# Vibranium-f — Corne rev4.1 mini

A QMK keymap for `crkbd/rev4_1/mini` (40 keys), built on a Hands Down
Vibranium-f base with three adaptive keys — Magic, More and Arcane — and a
family of same-finger vertical chords.

```bash
qmk compile -kb crkbd/rev4_1/mini -km vibranium_f
```

Getting the result onto the keyboard is under [Flashing](#flashing).

**Open `layers.html` for a drawn diagram of all nine layers.** It is a single
self-contained file — no CDN, no fonts, no build step — so it works offline and
can be sent to anyone. The ASCII art in this file and in `keymap.c` covers only
the three layers worth memorising: Base, Nav and Symbols.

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
enum layers { _BASE, _QWERTY, _NAV, _SYM, _NUM, _QFN, _LANG, _SYS, _MOUSE };
```

The two default layers must stay first. A default layer is looked up at its bit
position, so a high default layer shadows every layer beneath it — putting
`_QWERTY` last is what broke layer switching once already.

| Layer | Reached by | Purpose |
|---|---|---|
| `_BASE` | default | Vibranium-f typing layer |
| `_QWERTY` | Sys → QWERTY (persistent) | [QWERTY for a guest, and as a fallback](#the-qwerty-layer) |
| `_NAV` | hold Repeat, right inner thumb | Arrows, editing, clipboard, tab and window switching, Reverse Repeat |
| `_SYM` | hold Space, right middle thumb | Symbols and programming punctuation |
| `_NUM` | hold R (left inner thumb) **or** hold O | Numbers and F1–F15 |
| `_QFN` | hold Fn, right inner thumb, on QWERTY only | QWERTY's digits, symbols, Esc, Tab and Enter |
| `_LANG` | tap Lang, left extra column top | One-shot Compose layer; explicit fallback to Arcane |
| `_SYS` | hold Sys, either extra column home; or [lock it](#the-sys-lock) | Media, brightness, boot, layer switching |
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

**A starter is the character that was typed.** Shift with a digit or a
punctuation key types another character, and the rules that apply are that
character's: Shift with the `1` of the number pad is `!`, so Magic makes `!=`
and Arcane does nothing, exactly as after the `!` of the Sym layer. The same
goes for the minus that Caps Word turns into an underscore. Letters are not
affected — Shift with a letter is that letter, capitalised.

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

**A second `!`, on trial.** While Space is held, the right inner home key —
Magic on the base layer — types `!`, the same character as the one on `X`, for
the other hand (SYM design v1; it was a second minus, and the minus on `P`
stays). With Space still down a second press is `!!`; with Space let go the key
is Magic again, so `!` Magic is `!=` from one key. The mark needs Space to be a
hold. Straight after a letter, inside the 150 ms of Flow Tap, Space is a space
and the key under the mark is then Magic after a space: `No the`, where the
mark on `X` gives `No x`. `tests/qmk/vibranium_f/test_sym.cpp` has both sides of
that line.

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

Tap repeats, hold opens `_NAV`.

Repeat copies **the last character that reached the host, in the case it had**.
After a key you pressed, that is the key with the mods held at the time. After
an adaptive rule it is the rule's last letter — `t` Arcane Repeat is `tschh`,
`Shift+A` Magic Repeat is `TT`. After a Compose character it is that character:
`c` Arcane Repeat is `çç`, and a character tapped from the Lang layer is
repeated the same way, capital or small as it was typed. Repeat closes the
adaptive context like any other key.

Every character of the Sym layer and the Num pad is such a key, whether or not
an adaptive rule starts from it: `%` Repeat is `%%`. Where Shift only *chooses*
the character, Repeat gives that character again whatever Shift is doing by
then: Shift+Period is `/`, and Repeat is another `/`, not `?`, with the Shift
let go or still held. The other way round, Period and then Repeat with Shift
held is `..`. That is Period, Comma and Apostrophe only; a letter repeated with
Shift held is a capital, as it always was. Inside Caps Word a minus is typed as
an underscore, and so is its Repeat.

**Repeat never reaches back.** It holds the last thing you did, or nothing. A
key it cannot replay makes it forget: Enter, Esc, a function key other than
`F3`, a media key, a command of the Sys layer, a dead position, and every
pointer movement, scroll and click of the Mouse layer. So Nav+`H`, Enter,
Repeat deletes once, and Repeat then stays silent until the next key it does
remember; and a click is never clicked again by the thumb. What is not an
action leaves the memory alone: a modifier, a layer that is held or one-shot
(Nav, Sym, Num, Sys, a tapped Lang), Caps Word, an adaptive key with nothing
to act on, Repeat itself and Reverse — and getting into the Mouse layer,
getting out of it and its precision thumb, so a visit to Mouse in which
nothing is moved or clicked leaves Repeat what it had. The rule is written
that way round on purpose (`hd_repeat_keeps`): a key added to a layer later is
either remembered or makes Repeat silent, never skipped.

It repeats commands the same way: a movement with the Shift or Ctrl that was
held with it, so a selection made on Nav is extended by Repeat after everything
has been let go. `F3` is the one function key it remembers, so that find-next
on `_NUM` can be repeated and reversed from outside `_NUM`.

Repeat is a private implementation (`hd_do_repeat`), not QMK's built-in, because
calling `tap_code16(QK_REP)` from a custom dual-role key does not reliably work.
`REPEAT_KEY_ENABLE` stays on for `QK_AREP` and
`get_alt_repeat_key_keycode_user`. The tap side of `REP_NAV` must never reach
QMK: letting it through registered `KC_F24` and never released it.

**Priority:** Nav quality beats perfect ultra-fast Repeat edge cases. Do not make
Nav worse to fix a rare Repeat timing issue.

### The Nav layer

Each cell is what the key does while the Repeat thumb is held; the keys are in
the same places as on the base layer diagram above.

```text
  Cut   Undo  Copy  Paste Save    ||   PgUp     Home    ↑     End    Bspc
  Alt   Ctrl  Gui   Shift Tab     ||   PgDn      ←      ↓      →     Del
  Win   Find  ⇤Tab  Tab⇥  ⇧Tab    ||   Reverse  ←word  word→  ^Bspc  ^Del

  extra cols and the other five thumbs: transparent
```

This is NAV design v1 of 23 December 2026, and it moved things that had been in
the fingers for a while: **Nav+X now cuts** and Undo is on Nav+W; **Backspace is
above Delete**, where it used to be below; Find, Shift+Tab and the window
switcher changed keys; bare Insert is gone.

| Keys | Send |
|---|---|
| `X` `W` `J` `P` | Ctrl+X, Ctrl+Z, Ctrl+S, Ctrl+F |
| `M` `G` | Ctrl+Insert and Shift+Insert — copy and paste that also work in a terminal, and what the NixOS Super+C / Super+V remaps send. Ctrl+C and Ctrl+V are still the home-row Ctrl with `c` or `v` on the base layer. |
| `S` `C` `N` `T` | Alt, Ctrl, Gui, Shift as plain modifiers. `T` with any movement selects; `C` adds Ctrl to the arrows, Home and End; `N` with the arrows is left to Hyprland; `T`+`W` is Ctrl+Shift+Z. |
| `K` `V` | Tab and Shift+Tab |
| `D` `L` | Ctrl+Tab and Ctrl+Shift+Tab |
| `U` `O` | Ctrl+← and Ctrl+→ |
| `'"` `H` | Backspace and Delete, with Ctrl+Backspace on `Y` and Ctrl+Delete on `B` below them |
| `F` | the window switcher, below |
| More | Reverse Repeat, below |

To correct something: Nav+`U` back a word, let go, tap Repeat for each further
word, then the Nav arrows to fine-tune. With Nav released the Backspace thumb is
where it always is; `'"` is the Backspace for when Nav stays down.

### Window switching

Nav+`F` presses Alt and taps Tab, so the first tap already moves to the next
window, and **Alt then stays down for as long as Nav does.** `K` steps forward
and `V` steps back — they are Tab and Shift+Tab anyway — and `F` again steps
forward too. Releasing Nav releases the Alt, which is what commits the choice.
There is no timeout.

Any other key ends it first: the Alt is released, then that key does what it
does, so Nav+`F` then `P` is a window switch followed by a clean Ctrl+F. A
modifier counts as another key, which is why Ctrl then `K` straight after a
switch is Ctrl+Tab and never Ctrl+Alt+Tab. Stepping back is `V`, not Shift+`K`.

The switcher's Alt is a *weak* modifier, which QMK keeps apart from the
modifiers of held keys. An Alt you are holding yourself is therefore never
released by the switcher ending — and Nav+`F` then `P` with Alt held arrives as
Alt+Ctrl+F, because that Alt is yours. QMK also clears weak modifiers behind
the keymap's back — on every key press, and after a key its chord code has
held back — so the rule is kept at two stops. `pre_process_record_user()` sees
every key event at the moment it happens: a step or a key release puts the Alt
back, any other press ends the switcher. `process_record_user()` applies the
same rule again when the key is acted on, for a press that was still waiting
for QMK to decide that the Nav thumb is a hold when `F` started the switcher.

**Starting the switcher forgets the last command.** What Repeat held was meant
for the window you are leaving, and a stray tap of the thumb in the next one
would replay an edit or a paste there. So the first `F` blanks what Repeat
remembers — key or Compose character — which leaves Reverse Repeat with
nothing to reverse, and blanks QMK's own history for the Alt Repeat of the
QWERTY route. All three are silent until you press a new command: Nav+`H`,
`F`, then Repeat is one Delete and nothing more, and `e` Magic, Nav+`F`, Repeat
leaves `es`. Steps and key releases never put the old command back. The key
that ends the switcher is a new command like any other, so Nav+`F` `O`, Repeat,
Nav+More is word right twice, then word left.

Only Nav+`F` does this. A plain Nav hold, the Nav shortcuts, and an Alt+Tab
made by hand with `S`+`K` clear nothing — that last one is an ordinary command,
which Repeat sends again.

### Reverse Repeat

Nav+More sends the opposite of the last command, once per tap. It knows nine
pairs and nothing else:

| Pair, either direction | Shift |
|---|---|
| ← / →, ↑ / ↓ | kept |
| Ctrl+← / Ctrl+→, Ctrl+↑ / Ctrl+↓ | kept |
| Home / End, Ctrl+Home / Ctrl+End, PgUp / PgDn | kept |
| F3 / Shift+F3, Ctrl+Tab / Ctrl+Shift+Tab | toggled |

- **It reverses a command, not a position.** Nav+`U`, Repeat, Nav+More, More,
  Repeat is word left, left, right, right, left: reversing twice goes on in the
  reverse direction, and Repeat still goes the original way. A fresh movement
  sets a new direction.
- **A selection is reversed as a selection.** The Shift is remembered with the
  command, so Nav+`T`+`O`, release `T`, More is Ctrl+Shift+→ then Ctrl+Shift+←.
- **A shortcut key and held modifiers are the same command.** `U` and `C`+`A`
  are both Ctrl+←; `L`, `T`+`D`, `C`+`V` and `C`+`T`+`K` are all
  Ctrl+Shift+Tab.
- **Anything else in between cancels it.** After Tab, Shift+Tab, a window
  switch, a Super chord, text, a chord, an edit, a clipboard command or any
  other key, More does nothing; it never reaches back to an older movement and
  never makes up an opposite for the key in between. Modifiers and layer holds
  are not "anything else": the direction survives releasing Shift, leaving and
  re-entering Nav, and leaving `_NUM` after F3.
- **A held modifier that is not part of the reverse chord blocks it.** More
  then sends nothing and leaves the modifier alone; release it and More works.
  This includes the Shift of a Shift+F3 or Ctrl+Shift+Tab you have just made:
  their reverses are F3 and Ctrl+Tab, with no Shift.
- With `_NUM` still held, More is the `.` of the number pad, because `_NUM`
  lies above `_NAV`. Release it first.

Reverse has no history of its own. It reads what Repeat would replay
(`hd_repeat_last` and its mods) and never writes to it, so the two cannot
disagree about the command. One flag, `hd_rev_ok`, says whether that memory may
be reversed: it opens on one of the nine and closes at any other press that is
not a modifier, a layer hold, Repeat or Reverse itself. The flag is needed
because Repeat's memory is wider than what may be reversed: it outlives Caps
Word, a tapped Lang and an adaptive key with nothing to act on, which Reverse
must not reach past, and it is also written by what the Alt Repeat of the
QWERTY route sends, which nobody pressed.

### Nav from QWERTY

QWERTY opens `_NAV` from two keys of its own, so there the right inner thumb of
`_NAV` is a free key. It stays `QK_AREP`, QMK's Alt Repeat, as it was — left
transparent it would be QWERTY's Fn. From the base layer that thumb is the key
holding Nav and cannot be pressed.

Alt Repeat is not Reverse Repeat. It keeps QMK's own history and QMK's generic
alternates (Delete gives Backspace), which Reverse deliberately does not have.
The two are kept apart: what Alt Repeat sends is not a command Reverse will
reverse, and a window switch leaves Alt Repeat nothing to alternate.

## The Sys lock

Sys is a held layer: either extra-column home key, for as long as it is down.
For a run of commands — volume, then brightness, then the next track — the
same layer can be locked on with nothing held.

| | |
|---|---|
| Lock | hold Space until Sym is on, tap Arcane, let Space go |
| Unlock | tap Arcane |

Both taps are swallowed: Arcane does nothing else with them. Locked, the whole
board glows a dim green; the thumbs still type, as they do with a Sys key
held.

**It is hard to do by accident, on purpose.** The lock is made only when all
of this holds:

- Sym was already on when Arcane went down: at least the tapping term, 250 ms,
  after Space. That is the same line QMK draws. An Arcane rolled over a Space,
  or tapped inside a short one, comes before it and never locks, whatever QMK
  then makes of the Space.
- Arcane is the first key since. Space-hold, `@`, Arcane is still `€`.
- Nothing else is going on: Vibranium is the default layer, no other layer is
  on (Nav, Num, a tapped Lang, Mouse, a Sys key held), no modifier is down, the
  hands are not swapped.

A Space pressed within 150 ms of a letter is a typed space (Flow Tap) and
holds no layer, so the gesture needs the same short pause as any Sym hold.

**One map.** Locked, every key does what it does with a Sys key held. The one
exception is Boot.

**Boot wants a Sys key down.** By the lock alone both Boot keys are dead. With
a Sys key held they are Boot, locked or not; let the key go and they are dead
again. Of two Sys keys held, letting either go already disarms it — that is
when QMK's held layer ends too — so the lock adds no way of reaching Boot that
was not there before.

**What ends it,** besides Arcane: selecting a default layer (Sys + `M` or
Sys + `G`, also when it is the one already in use), the Mouse layer coming on,
and the keyboard waking up. It is never stored, so after power-up there is
none. A Sys key pressed and let go under the lock leaves it on.

**Repeat and the rest.** The two taps are presses of Arcane with nothing to act
on: Repeat keeps what it had, Reverse Repeat closes, the adaptive context is
spent. A command under the lock makes Repeat forget, as it does with a Sys key
held.

The light waits for the blue start-up pulse or the white wake pulse to finish,
and Boot's red replaces it. It is the one part of this the tests cannot see.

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

## The Mouse layer

Pointer, wheel and buttons under the right hand, for when a hand should not
leave the keyboard. It is laid out like Nav: the pointer where Nav has its
arrows, the wheel where Nav has Page Up, Page Down, Home and End.

| | inner | index | middle | ring | pinky |
|---|---|---|---|---|---|
| top | scroll up | scroll left | pointer up | scroll right | · |
| home | scroll down | pointer left | pointer down | pointer right | left button |
| bottom | · | left button | right button | middle button | · |

Everything else passes through to the layer beneath: the left hand with its
home-row modifiers, so Shift- and Ctrl-click work, and the extra columns. The
chords of the right hand are made of positions the layer has taken, so they
are off while it is on; `T+K` still gives `q`.

**In and out.** Sys + `J` from either default layer, and `J` alone to leave.
It is a toggle, not a hold: you are usually in it for a while.
From Vibranium there is a second way in, on trial, on the two inner thumbs:
hold Repeat until Nav is on, tap `R`, let Repeat go. The tap is swallowed and
Mouse is on, at its ordinary speed; the thumb that is still down stays the Nav
hold until it comes up, and only a fresh press of it is the precision thumb.
It takes the place of one thing, an `r` typed as the very first key of a
fresh Nav hold, and like the [Sys lock](#the-sys-lock) it is narrow on
purpose. Nav was already on when `R` went down: the tapping term, 250 ms,
after the thumb. `R` is a clean tap: nothing else goes down before it is let
go, and the thumb is still down then. And nothing else is going on: Vibranium
is the default layer, no other layer is on, no modifier is down, the hands are
not swapped. `R` held is still the Num hold, and every other `R` an `r`.

**Release on key-up.** A button, a movement or a scroll that is still held
when the layer is left ends when its own key comes up, once, and the key types
nothing. QMK remembers what a key was pressed as; no strict layer-release
option is set that would cut it short.

**The precision thumb.** The right inner thumb, held, makes the pointer and
the wheel move by their smallest step: 1 every 20 ms, one notch every 80 ms,
and no ramp. A second of it is 49, where the ordinary speed is in the
thousands by then. A tap of it does nothing; there is no timer and no latch.
While the layer is on it takes the place of Repeat and Nav on that thumb, and
on QWERTY of the Fn hold and Alt Repeat; they are back when the layer is
left. A thumb that was already holding Nav when the layer came on is still the
Nav hold until it is let go. The other five thumbs pass through.
Pressing it during a movement slows the movement at once. Letting it go does
not start the ramp over: QMK has gone on counting underneath, so the pointer
is at once as fast as if the thumb had never been down.
It is `MS_ACL0`, but not QMK's "combined" mode, which is the stock way to get
a step of 1 from that key: in this QMK that mode takes the acceleration away
from an ordinary scroll. `keymap.c` says how the same step is had without it,
at `case MS_ACL0`; defining `MK_COMBINED` in `config.h` hands the key back to
QMK.

**Two left buttons.** `U` is for clicks. `H` is the same button under the
pinky, to hold for a drag: the other three fingers then reach every direction.
A tap of `H` clicks too. QMK keeps no count of the two, so with both down,
letting either go releases the button.

**Speed** is QMK's accelerated mode with its default settings but for one, on
trial: the pointer's top speed is 8 where QMK has 10 (`MOUSEKEY_MAX_SPEED` in
`config.h`), because long holds of a direction felt too fast. The pointer
moves 8 when a direction goes down and then every 20 ms, growing over 30 steps
to 64 at a time, which it reaches after 0.6 s; at 10 the top was 80. The ramp
keeps its length, so it is gentler all the way: a second of travel is 2138
where it was 2678, a quarter of a second 169 where it was 212, and a short tap
14 where it was 15. The first step and the timing are untouched, and so is the
wheel: one notch, then one every 80 ms for the first three quarters of a
second, growing to 8 at a time after 3.2 s. `tests/qmk` has both ramps report
by report.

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

## The QWERTY layer

Sys + `G` makes QWERTY the default layer, and it is still the default after the
keyboard has been unplugged. It is there for handing the keyboard to somebody
else, and as a fallback. Sys + `M` goes back to Vibranium: on QWERTY that key
is the `E`. From here on this section names keys by their QWERTY letters.

```text
  Q W E R T   ||   Y U I O P
  A S D F G   ||   H J K L ;
  Z X C V B   ||   N M , . /

  extra cols   Lang / Sys           ||   Nav / Sys
  thumbs       CapsWord  Lang  Nav  ||   Fn  Space  Bspc
```

Hold **Fn**, the right inner thumb, for what the letter keys cannot type:

```text
  1    2    3    4    5     ||   6    7    8    9    0
  !    @    #    $    %     ||   ^    &    *    (    )
  Esc  Tab  `    -    =     ||   [    ]    \    '    Enter
```

The ten marks of the home row are typed outright and need no Shift. Enter is
Fn + `/` and nowhere else. Fn is a hold and nothing more: tapped it sends
nothing, nothing latches, and the extra columns and the thumbs under it are
QWERTY's own. The layer is `_QFN`, and only QWERTY has a key for it.

**Lang** is on the left extra column, as on Vibranium, and again on the left
middle thumb. Both are the same one-shot key: tap it, let it go, type one
character, and the key after that is QWERTY again. The 22 characters are where
the Lang layer has always had them:

```text
  .  .  ñ  ç  ß   ||   á  é  í  ó  ú
  .  .  ¿  ·  €   ||   à  è  ì  ò  ù
  .  .  ¡  .  .   ||   ä  ë  ï  ö  ü
```

A dot is a position Lang leaves alone: the key types its own letter and the
Lang is spent. Each character goes out as a [Compose
sequence](#accented-characters--compose-not-unicode), so it needs what that
section says the host needs.

**The right inner thumb** is one of three keys, by what is on when it goes
down:

| When it goes down | The thumb is |
|---|---|
| nothing else is on | Fn, for as long as it is held |
| either Nav key is held | Alt Repeat ([Nav from QWERTY](#nav-from-qwerty)); Nav + `N` is the separate Reverse Repeat |
| Mouse is on, with or without a Nav key | Precise, the slow step of [the Mouse layer](#the-mouse-layer) |

Whatever it was when it went down, it is that until it comes up; the next
press is read afresh. Fn ranks above Nav and below Lang, Sys and Mouse. So with
Fn held first and a Nav key second, the letter keys are Fn's; with a Nav key
first, the thumb never becomes Fn.

What QWERTY does not have: Magic, More, Arcane and Repeat; the Sym and Num
layers, for which Fn stands in; [the Sys lock](#the-sys-lock); and the second
way into Mouse — Nav + `R` is a paste there. Sys + `T` switches Mouse on and
`T` alone leaves it, as on Vibranium.

Until QWERTY v2 (30 December 2026) the left middle thumb was a second Space
and the right inner thumb held Sym. The layer then had no Enter, no Escape, no
digits and no quotes at all.

### Home-row holds

```text
  Alt  Ctrl  Gui  Shift   .    ||    .   Shift  Gui  Ctrl  Alt
   A    S     D     F     G    ||    H     J     K     L    ;
```

Vibranium's modifiers on Vibranium's positions: held, the home row is those
eight modifiers, and tapped it is its letters. `G` and `H` are plain. Nothing
about their timing is QWERTY's own. They are decided by the same tapping term,
Permissive Hold, Chordal Hold and Flow Tap as Vibranium's
([Timing](#timing)), and a test plays the same presses on both layers and
compares what comes out.

In practice:

- A hold with a key of the **other** hand is a chord, also when pressed
  quickly: `L` with `C` is Ctrl + C. A key of the **same** hand tapped inside a
  hold is two letters.
- A home-row key that goes down within 150 ms of the key before it is a letter
  at once and stays one, however long it is then held. A Shift straight after
  a letter or a space needs that short pause first.
- **Shift first.** On Fn and on Lang, `F` and `J` are other keys, so the Shift
  has to be down before the thumb. Use the Shift of the hand that is not
  typing the character.

With a Shift every printable character has a route. Shift with `; , . /` is
`: < > ?`. Shift, then Fn, gives the other halves of Fn's bottom row:

```text
  .   .   ~   _   +     ||   {   }   |   "   .
```

Shift, then Lang, gives the capital of a Lang character: `J`, Lang, `E` is Ñ.

### Vibranium's chords on QWERTY

QMK matches a chord by keycode on whatever layer is on, so Vibranium's
[chords](#chords) land on QWERTY wherever their letters are. `J` + `G` used
to type `z` there. `J` is a mod-tap now, which is a different keycode, so it
no longer does: rolled in either order the two are a `j` and a `g`.

Three QWERTY letters are still chord keys — `G`, `Y` and `U` — and so is
Escape under Fn. No chord can form with them, because the partner key is not
on QWERTY, but a lone press of one waits out its chord term, 45 or 55 ms,
before it is sent. The order of what is typed does not change. Sys + `Z`
switches the chords off until the keyboard is unplugged, and the wait with
them.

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
| `cases/firmware.tsv` | hand-written: stale context, commands, holds, the accent cycle, the code rules, Nav cancelling what was pending |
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

| File | What it holds |
|---|---|
| `qwerty.hpp` | the forty positions by what QWERTY has on them, for the two QWERTY files |
| `test_qwerty.cpp` | the QWERTY layer and its Fn layer: both layers read from the keymap and typed, Fn as a hold and nothing else, the right inner thumb by what is on when it goes down and in every release order, the rank of Fn against Nav, Lang, Sys and Mouse, both Lang keys with all 22 characters, the exit from Mouse with precision held and a drag under way, the way back to Vibranium, and the default layer after a power cycle |
| `test_qwerty_holds.cpp` | the home-row holds of QWERTY: the eight keys tapped, held and in a chord, the same twelve ways of pressing each one played on Vibranium and on QWERTY and compared, a route for each of the 95 printable characters typed slowly and quickly, Shift before Fn and before Lang with every capital, Ctrl + C and V, Caps Word, text typed at speed and rolled, what a tap and a hold leave in Repeat's memory, and what Vibranium's chords still do there |
| `events.hpp` | the fixture: the real layers on QMK's test matrix, and every report QMK sends |
| `test_sym.cpp` | the Sym layer: the nine rows of the SYM design note, the whole layout, release order, a Sym hold against a tapped Space |
| `test_events.cpp` | the base layer and the adaptive keys |
| `test_mouse_entry.cpp` | the second way into the Mouse layer, Nav held and R tapped: the gesture step by step, where its line is to the millisecond, an R that is held, rolled, late or modified, every layer and mode that refuses it, and Repeat, Reverse Repeat and the adaptive keys around it |
| `test_sys.cpp` | the Sys and Mouse layers: every position under both Sys keys and in both release orders, as key, consumer and mouse reports; the default layer, the chords switch, Boot, Mouse with a Sys key held over it, the layer order, and Repeat after a command |
| `test_sys_lock.cpp` | the Sys lock: the gesture and where its line is to the millisecond, everything that must not lock, every position locked against the same position held, Boot by the lock alone and with a Sys key, what ends the lock, and Repeat, Reverse Repeat, the adaptive keys and Caps Word around it |
| `test_nav.cpp` | the Nav layer: the layout, Reverse Repeat, the window switcher, the QWERTY routes |
| `mouse.hpp` | the Mouse layer's layout, written down once for its tests, and how they get into the layer and out |
| `test_mouse.cpp` | the Mouse layer: every position from both default layers, the ones it leaves open against the same key without the layer, in and out by Sys + J, release on key-up across the exit, buttons, chords |
| `test_mouse_speed.cpp` | how fast the pointer and the wheel go: every report of a held key with its size and its millisecond, in all eight directions, and how far a hold of a given length gets |
| `test_lang.cpp` | Repeat after a character typed from the Lang layer: all 22 positions, with and without Shift |
| `test_mouse_precision.cpp` | the precision thumb of the Mouse layer: a tap that does nothing, both default layers, the step of 1 report by report on all four axes, changing speed during a movement, a drag in eight directions and every order of letting go, and leaving the layer with the thumb down |
| `test_sym_repeat.cpp` | Repeat after a symbol: every position of the Sym layer and the Num pad, Shift with the three punctuation keys, Caps Word |
| `test_repeat_forget.cpp` | Repeat after a key it cannot replay: ten such keys after ten kinds of remembered thing, the presses that are not actions, and the three punctuation keys with Shift held at the Repeat |
| `test_mouse_repeat.cpp` | Repeat and Reverse Repeat around the Mouse layer: every pointer, wheel and button key after seven kinds of remembered thing, the memory looked at directly with the layer still on, a visit with nothing moved or clicked in five variations, and the Alt Repeat of the QWERTY route |
| `test_num.cpp` | the Num layer: all thirty keys under both holds and with every combination of modifiers, the layer order, Repeat and Reverse Repeat after every key, the adaptive keys after every key, Caps Word, numbers typed at speed, and what a hurried hold does |
| `test_shift_starter.cpp` | a symbol typed with Shift and a key of Num or Sym, or as a Caps Word underscore, gets the rules of the character it is: every such key with each adaptive key, with the Shift let go or still down |

The Nav layer is tested here and only here — the simulator has no layers and no
commands. `test_nav.cpp` checks what reaches the host as key presses with
their modifiers (`Ctrl+Left Ctrl+Right`) and, where the order of presses and
releases is the point, as the complete list of reports
(`Alt | Alt+Tab | Alt | -`). It has the nine check rows of the NAV design note,
every reverse pair in both directions with and without Shift, the held-modifier
conflicts, every kind of action that cancels a reversal, the switcher's Alt
through steps, interruptions and a separately held Alt, and the adaptive keys
being cancelled by Nav. The six rows of the NAV review note are there as well,
each with the thumb still undecided or already a hold and with Repeat tapped at
once or two seconds later: every command of the layer, typed text and Compose
characters are forgotten when the switcher starts, also when Nav is released
before a step key that is still down, and a fresh command is repeated and
reversed again. It does not know what any host application does with a chord.

### The Compose table — `tests/check-compose.py`

Reads `hd_compose_table[]` from `keymap.c` and looks every sequence up, in both
cases, in the Compose table libxkbcommon loads for the current locale. It reads
two files and sends no input.

### What none of this tests

Synthetic input, in a process, on a model of the host. Switch bounce, the scan
loop under load, the USB stack, the split link, whether the real host delivers
Compose into a given application, whether a hand really rolls the way a test
says it does, and whether any of it is comfortable all need the keyboard. So do
the lights — the test build has none — and what a host does with a media key
or a Print Screen.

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

- **`layers.html`** — all nine layers drawn in physical column order, with the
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
  `REDO`, `ALT_TAB`, `ALT_STAB` and `SELW_L` are defined but unused; `ALT_TAB`
  left the Nav layer when the window switcher took its place.
- Hand Swap is compiled in (`SWAP_HANDS_ENABLE`) and has no key. `SH_TOGG` was
  on Sys + More until the SYS v1 trial took it off; the position is dead.
- `get_alt_repeat_key_keycode_user` maps a held Ctrl or Alt with Tab, and a
  held Ctrl with Z, to their opposites. Only the Alt Repeat of the QWERTY route
  ever reaches it, because from the base layer the Nav thumb cannot be pressed.
- Straight after the Nav thumb goes down, before QMK has decided it is a hold,
  `T` and `K` pressed together are still the `T+K` chord and give `q`, not
  Shift+Tab. This is older than the current Nav layout. One key tapped first,
  or 250 ms, resolves the hold; `V` is Shift+Tab without the chord.
  `tests/qmk` pins it.
- The plain `q` on `_SYM` (hold Space) is the one `q` that no longer takes
  Magic for `qu`. The brief limits the suffixes to the two text routes, and
  both have them: `k` + Magic and the `T+K` chord in either order give `q`,
  then Magic for `qu` or More for `que`, with Shift giving `Qu` and `Que`. A
  `q` or `k` typed under Ctrl, Alt or Gui arms nothing.
- An accented vowel no longer takes Magic: `e` Arcane Magic used to give `és`
  as a side effect of how history was kept. The brief rules it out.
- The mirrored accents of the design notes (hold a punctuation key, tap a
  left-hand letter) are not implemented. The brief keeps them separate.
