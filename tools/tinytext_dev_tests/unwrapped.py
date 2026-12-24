#!/usr/bin/env python3
"""Find texts in plugins/cocoaui which are not translated: strings outside of _(), N_(), C_() and P_() that look like texts.

    unwrapped.py            list them, except those in unwrapped_exceptions.txt; exits with 1 if there are any
    unwrapped.py --all      list the exceptions too

A string looks like a text when it has two words or more, or when it is one capitalized word in a line which sets a
title, a label or the like. unwrapped_exceptions.txt has one "<file name>: <string>" per line; an entry which no longer
matches anything is an error too.
"""

import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.join(HERE, '..', '..', 'plugins', 'cocoaui')
EXCEPTIONS = os.path.join(HERE, 'unwrapped_exceptions.txt')

# Comments, character constants and strings, in the order in which they can hide each other
TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|\'(?:\\.|[^\'\\\n])+\'|@?"(?:\\.|[^"\\\n])*"', re.S)
MACRO = re.compile(r'\b(?:_|N_|C_|P_)\s*\((?:[^()]*,)?\s*$')
WORDS = re.compile(r'[A-Za-z]{2,}[,.:;!?]?\s+(?:%\S+\s+)?[A-Za-z(]')
WORD = re.compile(r'\W*[A-Z][a-z]{2,}\W*$')
SHOWN = re.compile(r'title|label|tooltip|message|stringValue|placeholder|addItem|actionName|informative', re.I)
# Not shown to the user: logs, exceptions, directives, SQL-like formats
HIDDEN = re.compile(r'NSLog|\btrace\b|trace_err|deadbeef->log|NSAssert|^\s*#|initWithLabel|fprintf|printf \("|\.label = @')


def strings(source):
    """Yields (line number, line, string) for the strings outside of the macros."""
    previous_end = 0
    wrapped = False
    for match in TOKEN.finditer(source):
        token = match.group(0)
        between = source[previous_end:match.start()]
        if token.startswith(('/', "'")):
            if token.startswith("'"):
                previous_end = match.end()
            continue
        # adjacent literals are one string; a plural form follows its singular form after a comma
        continues = wrapped and re.match(r'\s*,?\s*$', between)
        wrapped = bool(continues or MACRO.search(source[max(0, match.start() - 200):match.start()]))
        previous_end = match.end()
        if wrapped:
            continue
        start = source.rfind('\n', 0, match.start()) + 1
        end = source.find('\n', match.end())
        yield source.count('\n', 0, start) + 1, source[start:end], token.lstrip('@')[1:-1]


def is_text(line, string):
    if HIDDEN.search(line):
        return False
    return bool(WORDS.search(string) or (WORD.match(string) and SHOWN.search(line)))


def main():
    show_all = '--all' in sys.argv[1:]
    with open(EXCEPTIONS, encoding='utf-8') as f:
        exceptions = {line.rstrip('\n') for line in f if line.strip() and not line.startswith('#')}
    used = set()
    found = 0
    for folder, _, names in sorted(os.walk(ROOT)):
        for name in sorted(names):
            if not name.endswith(('.m', '.c')):
                continue
            path = os.path.join(folder, name)
            with open(path, encoding='utf-8') as f:
                source = f.read()
            for number, line, string in strings(source):
                if not is_text(line, string):
                    continue
                entry = '%s: %s' % (name, string)
                if entry in exceptions:
                    used.add(entry)
                    if not show_all:
                        continue
                else:
                    found += 1
                print('%s:%d: "%s"' % (os.path.relpath(path, ROOT), number, string))
    for entry in sorted(exceptions - used):
        found += 1
        print('unwrapped_exceptions.txt: no such string: ' + entry)
    print('texts which are not translated: %d' % found)
    return 1 if found else 0


if __name__ == '__main__':
    sys.exit(main())
