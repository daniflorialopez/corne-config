#!/usr/bin/env python3
"""Check the firmware's Compose sequences against this machine's Compose table.

    python3 tests/check-compose.py [COMPOSE_FILE]

Every accented character the keymap types goes out as Menu, then two ordinary
keys. This reads the sequences from hd_compose_table[] in keymap.c, turns each
key into the keysym a US layout gives it, and looks the pair up in the Compose
table libxkbcommon would load for the current locale.

It is a static check. It reads two files and sends no input. It says the table
resolves each sequence to the right character; it does not say the sequence
arrives -- that needs the keyboard, a host with compose:menu, and a text field.
"""
import glob
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
KEYMAP = os.path.join(os.path.dirname(HERE), 'keymap.c')

# What each row of hd_compose_table[] must come out as, lower then upper.
EXPECTED = {
    'XC_AACU': 'áÁ', 'XC_EACU': 'éÉ', 'XC_IACU': 'íÍ', 'XC_OACU': 'óÓ', 'XC_UACU': 'úÚ',
    'XC_AGRV': 'àÀ', 'XC_EGRV': 'èÈ', 'XC_IGRV': 'ìÌ', 'XC_OGRV': 'òÒ', 'XC_UGRV': 'ùÙ',
    'XC_AUML': 'äÄ', 'XC_EUML': 'ëË', 'XC_IUML': 'ïÏ', 'XC_OUML': 'öÖ', 'XC_UUML': 'üÜ',
    'XC_ENYE': 'ñÑ', 'XC_CCED': 'çÇ', 'XC_ESZ': 'ßẞ',
    'XC_IEXC': '¡', 'XC_IQUE': '¿', 'XC_EURO': '€', 'XC_MDOT': '·',
}

# keycode -> (keysym, shifted keysym) on a US layout
US = {
    'KC_QUOT': ('apostrophe', 'quotedbl'), 'KC_GRV': ('grave', 'asciitilde'),
    'KC_COMM': ('comma', 'less'), 'KC_DOT': ('period', 'greater'),
    'KC_MINS': ('minus', 'underscore'), 'KC_EQL': ('equal', 'plus'),
    'KC_1': ('1', 'exclam'), 'KC_SLSH': ('slash', 'question'),
}


def keysym(token, shift):
    m = re.fullmatch(r'S\((KC_\w+)\)', token)
    if m:
        token, shift = m.group(1), True
    m = re.fullmatch(r'KC_([A-Z])', token)
    if m:
        return m.group(1) if shift else m.group(1).lower()
    return US[token][1 if shift else 0]


def firmware_sequences():
    src = open(KEYMAP, encoding='utf-8').read()
    rows = re.findall(
        r'\[(XC_\w+)\s+-\s+XC_FIRST\]\s*=\s*\{(.+?),\s+(\S+?),\s+(HD_CASE_\w+)\}', src)
    if len(rows) != len(EXPECTED):
        sys.exit(f'check-compose: read {len(rows)} rows of hd_compose_table, expected {len(EXPECTED)}')
    for name, first, second, cased in rows:
        yield name, (keysym(first, False), keysym(second, False)), EXPECTED[name][0]
        if cased != 'HD_CASE_NONE':
            # hd_compose_send(): shift the second key, and the first too for BOTH.
            upper = (keysym(first, cased == 'HD_CASE_BOTH'), keysym(second, True))
            yield name, upper, EXPECTED[name][1]


def find_compose_file():
    if len(sys.argv) > 1:
        return sys.argv[1]
    for candidate in (os.environ.get('XCOMPOSEFILE'), os.path.expanduser('~/.XCompose')):
        if candidate and os.path.exists(candidate):
            return candidate
    locale = (os.environ.get('LC_ALL') or os.environ.get('LC_CTYPE')
              or os.environ.get('LANG') or 'en_US.UTF-8')
    roots = [d + '/X11/locale' for d in os.environ.get('XDG_DATA_DIRS', '').split(':') if d]
    roots += ['/usr/share/X11/locale'] + sorted(glob.glob('/nix/store/*-libX11-*/share/X11/locale'))
    for root in roots:
        path = os.path.join(root, locale, 'Compose')
        if os.path.exists(path):
            return path
    sys.exit(f'check-compose: no Compose file found for {locale}; pass one as an argument')


def compose_table(path):
    table = {}
    for line in open(path, encoding='utf-8', errors='replace'):
        m = re.match(r'<Multi_key> <(\w+)> <(\w+)>\s*:\s*"((?:[^"\\]|\\.)+)"', line)
        if m:
            table.setdefault((m.group(1), m.group(2)), m.group(3))
    return table


def main():
    path = find_compose_file()
    table = compose_table(path)
    bad = 0
    total = 0
    for name, keys, want in firmware_sequences():
        total += 1
        got = table.get(keys)
        if got != want:
            bad += 1
            print(f'MISMATCH {name}: Compose <{keys[0]}> <{keys[1]}> gives {got!r}, firmware expects {want!r}')
    print(f'{total - bad} of {total} sequences resolve as the firmware expects')
    print(f'in {path}')
    print('Static check of the table only. Delivery on the host is not tested.')
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
