#!/usr/bin/env python3
"""Make a pseudo language, which shows texts that are not translated and windows which are too narrow for long texts.

    pseudo.py LOCALEDIR     writes LOCALEDIR/xx/LC_MESSAGES/deadbeef.mo

Every text gets accents and brackets, and is about 40 % longer: "Open File(s)" becomes "[Öpéñ Fîlé(š)~~~~~]". LOCALEDIR
is the locale folder of a built player (Contents/Resources/locale on macOS). Then start it with "language xx" in its
configuration file. Needs the gettext tools.
"""

import os
import re
import subprocess
import sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
ACCENTS = str.maketrans('aceinosuyACEINOSUY', 'äçéîñöšüÿÅÇÉÎÑÖŠÜÝ')
# What must stay as it is: formats, markup, escapes, title formatting
FIXED = re.compile(r'(%[-+ #0-9.*$]*(?:hh|ll|[hlzjt])?[a-zA-Z@%]|<[^>]*>|&\w+;|\\.)')


def pseudo(text):
    parts = FIXED.split(text)
    parts[::2] = [part.translate(ACCENTS) for part in parts[::2]]
    letters = len(FIXED.sub('', text))
    if not letters:
        return text
    # msgfmt wants the same newlines at both ends
    lead, core, tail = re.match(r'((?:\\n)*)(.*?)((?:\\n)*)$', ''.join(parts)).groups()
    return '%s[%s%s]%s' % (lead, core, '~' * max(1, letters * 4 // 10), tail)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = os.path.join(sys.argv[1], 'xx', 'LC_MESSAGES')
    os.makedirs(folder, exist_ok=True)

    pot = subprocess.run(
        ['xgettext', '--from-code=UTF-8', '--keyword=_', '--keyword=N_', '--keyword=C_:1c,2', '--keyword=P_:1,2',
         '--files-from=po/POTFILES.in', '-o', '-'],
        cwd=ROOT, check=True, stdout=subprocess.PIPE, stderr=subprocess.DEVNULL).stdout
    english = subprocess.run(['msgen', '--no-wrap', '-'], input=pot, check=True, stdout=subprocess.PIPE).stdout.decode()

    header, _, entries = english.partition('\n\n')
    header = re.sub(r'charset=[\w-]+', 'charset=UTF-8', header)
    header = re.sub(r'"Plural-Forms:[^"]*"\n?', '', header) + '\n"Plural-Forms: nplurals=2; plural=(n != 1);\\n"\n'

    lines = []
    in_translation = False
    for line in entries.split('\n'):
        match = re.match(r'(msgstr(?:\[\d\])? )?"(.*)"$', line)
        if match and match.group(1):
            in_translation = True
        elif not match:
            in_translation = False
        if match and in_translation and match.group(2):
            line = '%s"%s"' % (match.group(1) or '', pseudo(match.group(2)))
        lines.append(line)
    # the format checks of msgfmt find it when pseudo() breaks a format
    subprocess.run(['msgfmt', '--check-format', '-o', os.path.join(folder, 'deadbeef.mo'), '-'],
                   input=(header + '\n' + '\n'.join(lines)).encode(), check=True)
    print('written: ' + os.path.join(folder, 'deadbeef.mo'))


if __name__ == '__main__':
    main()
