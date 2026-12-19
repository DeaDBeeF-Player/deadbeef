#!/usr/bin/env python3
"""List the files of a folder, for use in meson.build through run_command.

    list_files.py BASEDIR PATTERN... [--add=FILE]... [--exclude=PATTERN]... [--allow-empty]

Prints the matching files, one per line, relative to BASEDIR, sorted. Patterns are relative to BASEDIR, may start
with "..", and may use "**" for any number of folders. A single file is named with --add=FILE. An --exclude=PATTERN
is matched against the printed path ("*" also matches "/"); one which ends with "/" excludes a whole folder. A pattern
which matches nothing is an error, so that typos don't silently drop sources (unless --allow-empty).

In any meson.build (glob_cmd is defined by the top-level one):

    sources = files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'sub/**/*.c', '--add=other/main.cpp',
        '--exclude=windows/', check: true).stdout().splitlines())

Meson makes every run_command argument which names a file an input of the build definition: editing that file then
reconfigures the whole project. Hence a file name must be a part of its option ("--exclude=main.c"), and the other
forms ("--exclude main.c", a plain "main.c") are errors.

Meson does not notice added or removed files by itself: run "meson setup --reconfigure BUILDDIR" after that.
Untracked files match too, so exclude whatever an in-tree autotools build may have left behind.
"""

import argparse
import fnmatch
import glob
import os
import sys


def excluded(path, patterns):
    for pattern in patterns:
        if pattern.endswith('/'):
            pattern += '*'
        if fnmatch.fnmatchcase(path, pattern):
            return True
    return False


def main():
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('basedir')
    parser.add_argument('patterns', nargs='*')
    parser.add_argument('--add', action='append', default=[])
    parser.add_argument('--exclude', action='append', default=[])
    parser.add_argument('--allow-empty', action='store_true')
    args = parser.parse_intermixed_args()

    # see above: these would become inputs of the build definition
    for option in ('--add', '--exclude'):
        if option in sys.argv:
            parser.error('write "%s=...", not "%s ..."' % (option, option))
    for pattern in args.patterns:
        if not set('*?[') & set(pattern):
            parser.error('write "--add=%s" for a single file' % pattern)
    if not args.patterns and not args.add:
        parser.error('no patterns')

    os.chdir(args.basedir)

    result = set()
    for pattern in args.patterns + args.add:
        matches = [p.replace(os.sep, '/') for p in glob.glob(pattern, recursive=True) if os.path.isfile(p)]
        matches = [p for p in matches if not excluded(p, args.exclude)]
        if not matches and not args.allow_empty:
            sys.exit('list_files.py: nothing matches "%s" in %s' % (pattern, args.basedir))
        result.update(matches)

    for path in sorted(result):
        print(path)


if __name__ == '__main__':
    main()
