#!/usr/bin/env python3
"""Generate layers.html from keymap.c.

    python3 gen-layers.py            # rewrite layers.html
    python3 gen-layers.py --check    # exit 1 if layers.html is stale

layers.html used to be maintained by hand, and it drifted every time a rule
changed -- four Magic rules were added in one session and the diagram still
showed the old twelve. Everything that can go stale is now derived from
keymap.c: the key grids, the adaptive-key tables (read straight from
hd_rules[]), the chord badges on the base layer and the chord table.

What stays hand-written is the prose that cannot be derived -- layer names,
the one-line "how you get here", the side notes, and COMBO_NOTES below. A line
of hd_rules[] this script cannot read is an error, not a skipped row, so a new
rule can never silently vanish from the diagram.

The shell (CSS, markup, rendering JS) lives in layers.template.html.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
KEYMAP = os.path.join(HERE, 'keymap.c')
TEMPLATE = os.path.join(HERE, 'layers.template.html')
OUTPUT = os.path.join(HERE, 'layers.html')

# Sentinels for the transparent and blank keys. Deliberately NOT the strings
# "T" and "X": those are themselves key labels, and comparing by value made
# KC_T on QWERTY render as transparent and KC_X on Base render as blank.
T = '\x00trans'
X = '\x00none'

# --------------------------------------------------------------------------
# Editorial: everything below here is written by a human, not derived.
# --------------------------------------------------------------------------

LAYER_META = {
    '_BASE': dict(
        id='base', name='Base — Vibranium-f', how='default layer',
        chords=True,    # badges are placed by base_chords(), from the combos
        notes=[
            "Home rows are <code>S C N T</code> and <code>A E I H</code>; hold any of them for Alt Ctrl Gui Shift. Chordal Hold plus Flow Tap keep them out of the way during fast same-hand runs.",
            "The index finger covers three columns on each hand — index, inner and extra. Only <code>h</code> sits on a pinky home key, on the right.",
            "Two layer-taps survive on letters: <code>O</code> for Num on the right hand, <code>R</code> on the left inner thumb. Every other subhome hold was removed — a mistimed hold on a letter is the misfire that costs most.",
            "<code>Magic</code> and <code>More</code> share the right index-inner column; <code>Arcane</code> is the left middle thumb. All three act on the key tapped just before them — the tables below say how. The only <code>r</code> is the left inner thumb.",
        ]),
    '_NAV': dict(
        id='nav', name='Nav / Edit', how='hold Repeat — right inner thumb',
        notes=[
            "Arrows under the right home row, page and word motions around them, deleting on the pinky column: Backspace above Delete, and the whole-word versions on the bottom row. The left home row is four plain modifiers — hold <code>T</code> to select with any movement, <code>C</code> to add Ctrl.",
            "<code>Copy</code> and <code>Paste</code> are Ctrl+Insert and Shift+Insert, which also work in a terminal. <code>Win</code> presses Alt and taps Tab, and keeps Alt down until Nav is released: <code>Tab</code> steps on, <code>⇧Tab</code> steps back, any other key ends it first. Starting it forgets the last command, so Repeat and <code>Reverse</code> do nothing in the new window until you press a new one.",
            "<code>Reverse</code> sends the opposite of the last movement, once per tap, for nine pairs: arrows, Home/End and word jumps with or without Ctrl, PgUp/PgDn, F3 / Shift+F3 and Ctrl+Tab / Ctrl+Shift+Tab. A selection is reversed as a selection. Repeat still goes the original way. After anything else it does nothing.",
            "The right inner thumb is the key that holds this layer, so <code>AltRep</code> there is reached only from QWERTY, whose Nav keys are elsewhere.",
        ]),
    '_SYM': dict(
        id='sym', name='Symbols', how='hold Space — right middle thumb',
        notes=[
            "Shifted number row on the left. Brackets in matched pairs on the right: open on the home row, close on the bottom row directly below it.",
            "<code>q</code> and <code>z</code> live here as a fallback — the fast way to reach them is the <code>T+K</code> and <code>J+G</code> chords.",
            "The right inner home key is a second <code>!</code>, on trial: the same character as the one on <code>X</code>, for the other hand. Minus is on <code>P</code>. Let Space go and that key is Magic again, so <code>!</code> then Magic is <code>!=</code> from one key.",
        ]),
    '_NUM': dict(
        id='num', name='Numbers / Function', how='hold R — left inner thumb — or hold O',
        notes=[
            "Numpad under the right hand, F1&ndash;F15 under the left. <code>F13 F14 F15</code> replaced the old duplicate <code>0 . =</code>: they are unbound in most desktops, which makes them clean targets for window-manager and app shortcuts.",
            "Two ways in, on purpose. Left thumb when the right hand is typing digits; the right-hand <code>O</code> hold when the left hand is on the F-keys.",
        ]),
    '_LANG': dict(
        id='lang', name='Language / Compose', how='tap Lang — left extra column, top',
        notes=[
            "A one-shot layer: tap it, then tap the character. This is the explicit route — day to day the Arcane thumb key is faster, because it works from the letter you already typed.",
            "Laid out by mark, one row each: acute, grave, diaeresis. Repeat copies the character, capital or small as it was typed.",
        ]),
    '_SYS': dict(
        id='sys', name='System', how='hold Sys — either extra column, home row',
        notes=[
            "Held from either half, so it is reachable whichever hand is free. Media and brightness on the left, transport on the right.",
            "<code>Vibra</code> and <code>QWERTY</code> switch the persistent default layer. <code>Boot</code> sits on both extra columns and is the only destructive key on the board.",
            "It can be locked: hold Space until Sym is on, tap Arcane, let Space go. Arcane again unlocks, and so do <code>Vibra</code>, <code>QWERTY</code> and <code>Mouse</code>. Locked, the board glows green and everything here works except <code>Boot</code>, which wants a Sys key held.",
        ]),
    '_MOUSE': dict(
        id='mouse', name='Mouse / Scroll', how='Sys + J, or hold Nav and tap R — a toggle',
        notes=[
            "A toggle, not a hold — you are usually in it for a while. <code>J</code>, left inner column top, leaves it.",
            "The right hand as on Nav: the pointer where the arrows are, the wheel where Page Up, Page Down, Home and End are. Both <code>L click</code> keys are the same button: the bottom one for clicks, the pinky one to hold for a drag. Everything else falls through, so the left hand's modifiers go with a click.",
            "<code>Precise</code>, the right inner thumb, is a hold: pointer and wheel move by the smallest step for as long as it is down. It takes the place of Repeat and Nav on that thumb while this layer is on.",
        ]),
    '_QWERTY': dict(
        id='qwerty', name='QWERTY — guest and fallback', how='Sys → QWERTY — persistent',
        notes=[
            "For handing the keyboard to somebody else, and as a fallback. Sys + <code>E</code> — the <code>M</code> of Vibranium — goes back.",
            "No Magic, and nothing that locks or toggles. <code>Lang</code> and <code>Nav</code> are there twice each. <code>Fn</code>, the right inner thumb, holds the layer below and does nothing else; with a Nav key held that thumb is <code>AltRep</code>, and with Mouse on it is <code>Precise</code>.",
            "The home row holds Vibranium's modifiers on Vibranium's positions, with its timing: <code>A S D F</code> are Alt Ctrl Gui Shift and <code>J K L ;</code> are Shift Gui Ctrl Alt. Shift has to be down before <code>Fn</code> or <code>Lang</code>, where <code>F</code> and <code>J</code> are other keys.",
        ]),
    '_QFN': dict(
        id='qfn', name='Fn — QWERTY only', how='hold Fn — right inner thumb, on QWERTY',
        notes=[
            "What QWERTY's thirty letter keys cannot type: the digits where a full keyboard has them, their shifted marks one row below — typed outright, no Shift needed — and on the bottom row the keys a 40-key board has no room for.",
            "<code>Enter</code> is here and nowhere else on QWERTY. The extra columns and the thumbs are QWERTY's own.",
        ]),
}

# combo array name -> note
COMBO_NOTES = {
    'k_combo':  'harmless payload: Esc-then-a is the vim sequence most likely to misfire here',
    'f_combo':  'au is same-finger, so it cannot roll into the chord',
    'x_combo':  'x deletes a char in vim, so it goes on the chord you never type by accident',
    'v_combo':  '',
    'j_combo':  'top+home, not top+bottom — no two-row span',
    's_combo':  'heaviest chord letter on the least-loaded right finger',
    'z_combo':  'horizontal, index and inner columns, top row',
    'qu_combo': 'horizontal, home row — then Magic for qu, More for que',
}

# --------------------------------------------------------------------------
# Keycode -> display label.  "TOP|SUB|roles"; roles: mod layer adapt trans none warn
# --------------------------------------------------------------------------

LABELS = {
    '_______': T, 'XXXXXXX': X,

    'HRM_S': 'S|alt|mod',   'HRM_C': 'C|ctrl|mod', 'HRM_N': 'N|gui|mod',
    'HRM_T': 'T|shift|mod', 'HRM_A': 'A|shift|mod', 'HRM_E': 'E|gui|mod',
    'HRM_I': 'I|ctrl|mod',  'HRM_H': 'H|alt|mod',
    'QH_A': 'A|alt|mod',    'QH_S': 'S|ctrl|mod',  'QH_D': 'D|gui|mod',
    'QH_F': 'F|shift|mod',  'QH_J': 'J|shift|mod', 'QH_K': 'K|gui|mod',
    'QH_L': 'L|ctrl|mod',   'QH_SCLN': ';|alt|mod',

    'HD_MAGIC': 'Magic|adaptive|adapt', 'HD_MORE': 'More|adaptive|adapt',
    'HD_ARCANE': 'Arcane|adaptive|adapt',
    'REP_NAV': 'Repeat|nav|adapt', 'QK_AREP': 'AltRep|qwerty|adapt',
    'NAV_REV': 'Reverse|repeat|adapt', 'NAV_WIN': 'Win|switch|adapt',
    'SPC_SYM': 'Space|sym|layer', 'R_NUM': 'R|num|layer', 'O_NUM': 'O|num|layer',
    'LANG': 'Lang|osl|layer', 'SYS': 'Sys|hold|layer',
    'NAV': 'Nav|hold|layer', 'QFN': 'Fn|hold|layer',
    'CW_TOGG': 'Caps|word', 'MOUSE_TG': 'Mouse|toggle',
    'CM_TOGG': 'Combo|toggle', 'SH_TOGG': 'Swap|hands',
    'VIBRA': 'Vibra|default', 'QWERTY': 'QWERTY|default',
    'QK_BOOT': 'Boot|dfu|warn', 'COMPOSE': 'Compose',

    'P_DOT_SLSH': '. /', 'P_COMM_QUES': ', ?', 'P_QUOT_DQUO': '\' "',

    'KC_BSPC': '⌫|bspc', 'KC_ENT': '↵|enter', 'KC_ESC': 'Esc',
    'KC_TAB': 'Tab', 'KC_SPC': 'Space', 'KC_DEL': 'Del', 'KC_INS': 'Ins',
    'KC_NUM': 'NumLk', 'KC_PSCR': 'PrtSc', 'KC_SCRL': 'ScrLk', 'KC_PAUS': 'Pause',

    'KC_LALT': 'Alt', 'KC_LCTL': 'Ctrl', 'KC_LGUI': 'Gui', 'KC_LSFT': 'Shift',

    'KC_UP': '↑', 'KC_DOWN': '↓', 'KC_LEFT': '←', 'KC_RGHT': '→',
    'KC_PGUP': 'PgUp', 'KC_PGDN': 'PgDn', 'KC_HOME': 'Home', 'KC_END': 'End',

    'UNDO': 'Undo', 'CUT': 'Cut', 'COPY': 'Copy|ctrl ins', 'PASTE': 'Paste|shift ins',
    'SAVE': 'Save', 'FIND': 'Find', 'S_TAB': '⇧Tab',
    'PREVT': 'Prev|tab', 'NEXTT': 'Next|tab', 'ALT_TAB': 'Alt|tab',
    'WORD_L': '← word', 'WORD_R': 'word →', 'C_BSPC': 'Ctrl|⌫', 'C_DEL': 'Ctrl|del',

    'KC_MUTE': 'Mute', 'KC_VOLD': 'Vol -', 'KC_VOLU': 'Vol +',
    'KC_BRID': 'Bright -', 'KC_BRIU': 'Bright +',
    'KC_MPRV': '⏮', 'KC_MPLY': '⏯', 'KC_MNXT': '⏭', 'KC_MSTP': '⏹',

    'MS_BTN1': 'L click', 'MS_BTN2': 'R click', 'MS_BTN3': 'M click',
    'MS_UP': '↑', 'MS_DOWN': '↓', 'MS_LEFT': '←', 'MS_RGHT': '→',
    'MS_WHLU': 'Wh ↑', 'MS_WHLD': 'Wh ↓', 'MS_WHLL': 'Wh ←', 'MS_WHLR': 'Wh →',
    'MS_ACL0': 'Precise|hold',

    'KC_MINS': '-', 'KC_EQL': '=', 'KC_LBRC': '[', 'KC_RBRC': ']',
    'KC_BSLS': '\\', 'KC_SCLN': ';', 'KC_COMM': ',', 'KC_DOT': '.',
    'KC_SLSH': '/', 'KC_GRV': '`', 'KC_QUOT': "'",
}

SHIFTED = {
    'KC_1': '!', 'KC_2': '@', 'KC_3': '#', 'KC_4': '$', 'KC_5': '%',
    'KC_6': '^', 'KC_7': '&', 'KC_8': '*', 'KC_9': '(', 'KC_0': ')',
    'KC_MINS': '_', 'KC_EQL': '+', 'KC_LBRC': '{', 'KC_RBRC': '}',
    'KC_BSLS': '|', 'KC_SCLN': ':', 'KC_COMM': '<', 'KC_DOT': '>',
    'KC_GRV': '~', 'KC_SLSH': '?', 'KC_QUOT': '"',
}

# XC_* Compose keycodes -> the character they produce.
XC_CHAR = {
    'XC_AACU': 'á', 'XC_EACU': 'é', 'XC_IACU': 'í', 'XC_OACU': 'ó', 'XC_UACU': 'ú',
    'XC_AGRV': 'à', 'XC_EGRV': 'è', 'XC_IGRV': 'ì', 'XC_OGRV': 'ò', 'XC_UGRV': 'ù',
    'XC_AUML': 'ä', 'XC_EUML': 'ë', 'XC_IUML': 'ï', 'XC_OUML': 'ö', 'XC_UUML': 'ü',
    'XC_ENYE': 'ñ', 'XC_CCED': 'ç', 'XC_ESZ': 'ß',
    'XC_IEXC': '¡', 'XC_IQUE': '¿', 'XC_EURO': '€', 'XC_MDOT': '·',
}

KC_NAME = {'KC_SPC': 'Space', 'KC_DOT': '.', 'KC_SCLN': ';', 'KC_SLSH': '/',
           'KC_COMM': ',', 'KC_1': '1', 'KC_2': '2'}


def label(tok):
    if tok in LABELS:
        return LABELS[tok]
    if tok in XC_CHAR:
        return XC_CHAR[tok]
    m = re.fullmatch(r'S\((KC_\w+)\)', tok)
    if m:
        base = m.group(1)
        if base in SHIFTED:
            return SHIFTED[base]
        raise KeyError(f'no shifted label for {tok}')
    m = re.fullmatch(r'KC_([A-Z])', tok)
    if m:
        return m.group(1)
    m = re.fullmatch(r'KC_(\d)', tok)
    if m:
        return m.group(1)
    m = re.fullmatch(r'KC_(F\d{1,2})', tok)
    if m:
        return m.group(1)
    raise KeyError(f'no label for keycode {tok!r} -- add it to LABELS in gen-layers.py')


# --------------------------------------------------------------------------
# Parsing keymap.c
# --------------------------------------------------------------------------

def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', '', s, flags=re.S)
    return re.sub(r'//[^\n]*', '', s)


def split_top(s):
    out, depth, cur = [], 0, ''
    for ch in s:
        if ch == '(':
            depth += 1
        elif ch == ')':
            depth -= 1
        if ch == ',' and depth == 0:
            out.append(cur.strip())
            cur = ''
        else:
            cur += ch
    if cur.strip():
        out.append(cur.strip())
    return out


def parse_layers(src):
    body = src[src.index('const uint16_t PROGMEM keymaps'):]
    body = strip_comments(body)
    blocks = re.findall(
        r'\[(_\w+)\]\s*=\s*LAYOUT_split_3x5_3_ex2\((.*?)\n    \)', body, flags=re.S)
    if not blocks:
        sys.exit('gen-layers: found no LAYOUT blocks')
    out = []
    for name, raw in blocks:
        toks = split_top(raw)
        if len(toks) != 40:
            sys.exit(f'gen-layers: {name} has {len(toks)} keys, expected 40')
        rows = [[label(t) for t in toks[0:12]],
                [label(t) for t in toks[12:24]],
                [label(t) for t in toks[24:34]],
                [label(t) for t in toks[34:40]]]
        out.append((name, rows))
        if name == '_BASE':
            out.append(('_BASE_TOKENS', [toks[0:12], toks[12:24], toks[24:34]]))
    return out


ACUTE = {'a': 'á', 'e': 'é', 'i': 'í', 'o': 'ó', 'u': 'ú'}
VOWEL_CYCLE = [('a', 'á', 'à', 'ä'), ('e', 'é', 'è', 'ë'), ('i', 'í', 'ì', 'ï'),
               ('o', 'ó', 'ò', 'ö'), ('u', 'ú', 'ù', 'ü')]
ADAPTIVE_KEYS = ('MAGIC', 'MORE', 'ARCANE')
RULE_MACRO = re.compile(r'\s*HD_(APPEND_THEN|APPEND|REPLACE_THEN|REPLACE|COMPOSE)\s*\(')


def macro_args(line, start):
    """Arguments of the macro call whose '(' ends at `start`, split at top level.

    String-aware on purpose: the rule texts hold slashes, braces and stars, and
    the trailing comments hold "/*" and "*/" -- a regex that strips comments
    first eats the rule between them.
    """
    args, cur, depth, in_str, i = [], '', 1, False, start
    while i < len(line):
        ch = line[i]
        if in_str:
            cur += ch
            if ch == '\\':
                i += 1
                cur += line[i]
            elif ch == '"':
                in_str = False
        elif ch == '"':
            in_str = True
            cur += ch
        elif ch == '(':
            depth += 1
            cur += ch
        elif ch == ')':
            depth -= 1
            if depth == 0:
                args.append(cur.strip())
                return args
            cur += ch
        elif ch == ',' and depth == 1:
            args.append(cur.strip())
            cur = ''
        else:
            cur += ch
        i += 1
    sys.exit(f'gen-layers: unbalanced rule line: {line!r}')


def rule_text(arg):
    """The C string literal(s) of a rule, as the text that ends up on screen."""
    text = ''.join(re.findall(r'"((?:[^"\\]|\\.)*)"', arg))
    text = text.replace("\\'", "'").replace('\\\\', '\\')
    return re.sub(r'\^([aeiou])', lambda m: ACUTE[m.group(1)], text)


def starter_name(tok):
    m = re.fullmatch(r'S\((KC_\w+)\)', tok)
    if m:
        return SHIFTED[m.group(1)]
    return KC_NAME.get(tok, label(tok).lower())


def parse_rules(src):
    """Every row of hd_rules[], in table order.

    Each rule gets `full`: the complete text on screen once it has fired,
    counting the starter where the rule keeps it.
    """
    body = re.search(r'static const hd_rule_t hd_rules\[\] = \{\n(.*?)\n\};', src, flags=re.S)
    if not body:
        sys.exit('gen-layers: could not find hd_rules[]')
    rules = []
    for line in body.group(1).splitlines():
        if not line.strip() or line.strip().startswith('//'):
            continue
        m = RULE_MACRO.match(line)
        if not m:
            sys.exit(f'gen-layers: cannot read this line of hd_rules[]: {line!r}')
        kind, args = m.group(1), macro_args(line, m.end())
        if args[1] not in ADAPTIVE_KEYS:
            sys.exit(f'gen-layers: unknown adaptive key in {line!r}')
        rules.append(dict(
            src=args[0], key=args[1],
            replace=kind.startswith('REPLACE') or kind == 'COMPOSE',
            out=XC_CHAR[args[2]] if kind == 'COMPOSE' else rule_text(args[2]),
            then=args[3] if kind.endswith('_THEN') else None))

    arms = {}   # continuation token -> the rule that arms it
    for r in rules:
        r['cont'] = r['src'].startswith('HD_AFTER_')
        if r['cont']:
            continue
        r['starter'] = starter_name(r['src'])
        kept = '' if r['starter'] == 'Space' else r['starter']
        r['full'] = r['out'] if r['replace'] else kept + r['out']
        if r['then']:
            arms[r['then']] = r
    for r in rules:
        if not r['cont']:
            continue
        first = arms.get(r['src'])
        if first is None:
            sys.exit(f'gen-layers: nothing arms {r["src"]}')
        r['first'] = first
        r['full'] = (first['full'][:-1] if r['replace'] else first['full']) + r['out']
    return rules


def is_text_starter(rule):
    return re.fullmatch(r'KC_[A-Z]|KC_SPC', rule['src']) is not None


def base_chords(layers, combos):
    """Where each chord's badge goes on the base diagram.

    Derived rather than written down: the hand-written version had the x and k
    badges on each other's fingers for as long as the keymap comment did.
    """
    rows = dict(layers)['_BASE_TOKENS']
    v, h = [], []
    for keys, out in combos:
        spots = []
        for k in keys:
            hits = [(r, c) for r in range(3) for c, tok in enumerate(rows[r]) if tok == k]
            if len(hits) != 1:
                sys.exit(f'gen-layers: chord key {k} is not on the base layer exactly once')
            spots.append(hits[0])
        # Right-half display column: rows 0 and 1 hold twelve keys, row 2 ten.
        def right_col(r, c):
            return c - 6 if r < 2 else c - 4
        (r1, c1), (r2, c2) = sorted(spots)
        left = [c < (6 if r < 2 else 5) for r, c in ((r1, c1), (r2, c2))]
        if not any(left) and r2 == r1 + 1 and right_col(r1, c1) == right_col(r2, c2):
            v.append(dict(col=right_col(r1, c1), seam=r1, out=out))
        elif all(left) and r1 == r2 and (c1, c2) == (3, 4):
            h.append(dict(row=r1, out=out))
        else:
            sys.exit(f'gen-layers: do not know how to draw the chord {keys}')
    return dict(v=sorted(v, key=lambda d: (d['col'], d['seam'])), h=sorted(h, key=lambda d: d['row']))


def parse_combos(src):
    arrays = dict(re.findall(
        r'const uint16_t PROGMEM (\w+)\[\]\s*=\s*\{([^}]*?)COMBO_END', src))
    outputs = dict((m.group(2), m.group(1)) for m in re.finditer(
        r'\[(C_\w+)\]\s*=\s*COMBO\((\w+),\s*(KC_\w+)\)', src))
    # re-read properly: index -> (array, output)
    pairs = re.findall(r'\[(C_\w+)\]\s*=\s*COMBO\((\w+),\s*(KC_\w+)\)', src)
    terms = {}
    term_body = re.search(r'uint16_t get_combo_term\(.*?\{(.*?)\n\}', src, flags=re.S)
    if term_body:
        cur = []
        for line in term_body.group(1).splitlines():
            cm = re.search(r'case (C_\w+):', line)
            if cm:
                cur.append(cm.group(1))
            rm = re.search(r'return (\d+);', line)
            if rm:
                for c in cur:
                    terms[c] = rm.group(1) + ' ms'
                cur = []
    finger = {'k_combo': 'right index', 'f_combo': 'right index',
              'x_combo': 'right middle', 'v_combo': 'right middle',
              'j_combo': 'right ring', 's_combo': 'right ring',
              'z_combo': 'left index', 'qu_combo': 'left index'}
    rows = []
    for idx, arr, out in pairs:
        keys = [k.strip() for k in arrays[arr].split(',') if k.strip()]
        # Only the face of the key, not its "A|shift|mod" hold annotation.
        rows.append([' + '.join(label(k).split('|')[0] for k in keys),
                     label(out).lower(),
                     finger.get(arr, ''),
                     terms.get(idx, ''),
                     COMBO_NOTES.get(arr, '')])
    rows.sort(key=lambda r: (r[2].startswith('left'), r[2]))
    raw = [([k.strip() for k in arrays[arr].split(',') if k.strip()], label(out).lower())
           for idx, arr, out in pairs]
    return rows, raw


# --------------------------------------------------------------------------
# Emitting
# --------------------------------------------------------------------------

def js(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def row_js(row):
    cells = ['T' if c == T else 'X' if c == X else js(c) for c in row]
    return '[' + ','.join(cells) + ']'


def emit_layers(layers, chords):
    out = []
    for n, (name, rows) in enumerate(l for l in layers if l[0] != '_BASE_TOKENS'):
        meta = LAYER_META.get(name)
        if meta is None:
            sys.exit(f'gen-layers: no LAYER_META entry for {name}')
        parts = [f'{{ n:{n}, id:{js(meta["id"])}, name:{js(meta["name"])}, how:{js(meta["how"])},']
        if 'chords' in meta:
            v = ', '.join('{col:%d,seam:%d,out:%s}' % (c['col'], c['seam'], js(c['out']))
                          for c in chords['v'])
            h = ', '.join('{row:%d,out:%s}' % (c['row'], js(c['out']))
                          for c in chords['h'])
            parts.append('  chords:{')
            parts.append(f'    v:[ {v} ],')
            parts.append(f'    h:[ {h} ]')
            parts.append('  },')
        parts.append('  notes:[')
        parts.append(',\n'.join('    ' + js(x) for x in meta['notes']))
        parts.append('  ],')
        parts.append('  rows:[')
        parts.append(',\n'.join('    ' + row_js(r) for r in rows))
        parts.append('  ]}')
        out.append('\n'.join(parts))
    return 'const LAYERS = [\n' + ',\n\n'.join(out) + '\n];'


def table_js(name, rows):
    return (f'const {name} = [\n'
            + ',\n'.join('  [' + ','.join(js(c) for c in r) + ']' for r in rows)
            + '\n];')


def cell(rule):
    """What one adaptive key does to a starter: the text, and how it gets there.

    "text|r" replaces the starter, "text|c" is the accent cycle, "" is unassigned.
    """
    if rule is None:
        return ''
    return rule['full'] + ('|r' if rule['replace'] else '')


def emit_adapt(rules):
    """One row per starter: what Magic, More and Arcane each leave on screen."""
    by = {}
    order = []
    for r in rules:
        if r['cont'] or not is_text_starter(r):
            continue
        if r['starter'] not in by:
            by[r['starter']] = {}
            order.append(r['starter'])
        by[r['starter']][r['key']] = r
    cycles = {v[0]: ' '.join(v[1:]) + '|c' for v in VOWEL_CYCLE}
    for vowel in cycles:
        if vowel not in by:
            by[vowel] = {}
            order.insert(order.index('Space') if 'Space' in order else len(order), vowel)
    rows = []
    for starter in order:
        cells = [cell(by[starter].get(k)) for k in ADAPTIVE_KEYS]
        if starter in cycles:
            if cells[2]:
                sys.exit(f'gen-layers: {starter} has an Arcane rule and an accent cycle')
            cells[2] = cycles[starter]
        rows.append([starter] + cells)
    return table_js('ADAPT', rows)


def emit_cont(rules):
    """Continuations: first press, what it gave, second press, what it becomes."""
    rows = []
    for r in rules:
        if r['cont']:
            f = r['first']
            rows.append([f['starter'], f['key'].capitalize(), f['full'],
                         r['key'].capitalize(), r['full']])
    return table_js('CONT', rows)


def emit_code(rules):
    rows = [[r['starter'], r['key'].capitalize(), r['full']]
            for r in rules if not r['cont'] and not is_text_starter(r)]
    return table_js('CODE', rows)


def emit_arc():
    return table_js('ARC', [list(v) for v in VOWEL_CYCLE])


def emit_cb(rows):
    return ('const CB = [\n'
            + ',\n'.join('  [' + ','.join(js(c) for c in r) + ']' for r in rows)
            + '\n];')


def main():
    src = open(KEYMAP, encoding='utf-8').read()
    tpl = open(TEMPLATE, encoding='utf-8').read()

    layers = parse_layers(src)
    rules = parse_rules(src)
    combo_rows, combo_raw = parse_combos(src)
    n_layers = sum(1 for l in layers if l[0] != '_BASE_TOKENS')
    data = {
        '/*{{LAYERS}}*/': emit_layers(layers, base_chords(layers, combo_raw)),
        '/*{{ADAPT}}*/': emit_adapt(rules),
        '/*{{CONT}}*/': emit_cont(rules),
        '/*{{CODE}}*/': emit_code(rules),
        '/*{{ARC}}*/': emit_arc(),
        '/*{{CB}}*/': emit_cb(combo_rows),
        '{{N_RULES}}': str(len(rules)),
        '{{N_CHORDS}}': str(len(combo_rows)),
        '{{N_LAYERS}}': str(n_layers),
    }
    html = tpl
    for k, v in data.items():
        if k not in html:
            sys.exit(f'gen-layers: placeholder {k} missing from the template')
        html = html.replace(k, v)

    banner = ('<!-- GENERATED by gen-layers.py from keymap.c. Do not edit by hand;\n'
              '     edit keymap.c, or the prose in gen-layers.py, then re-run it. -->\n')
    html = banner + html

    if '--check' in sys.argv:
        current = open(OUTPUT, encoding='utf-8').read() if os.path.exists(OUTPUT) else ''
        if current != html:
            print('layers.html is STALE -- run: python3 gen-layers.py')
            return 1
        print('layers.html is up to date')
        return 0

    open(OUTPUT, 'w', encoding='utf-8').write(html)
    print(f'layers.html: {n_layers} layers, {len(rules)} adaptive rules '
          f'({sum(r["cont"] for r in rules)} continuations), {len(combo_rows)} chords')
    return 0


if __name__ == '__main__':
    sys.exit(main())
