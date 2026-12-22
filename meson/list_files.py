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
Untracked files match too, so exclude whatever other builds may leave in the source folder.

A build can check that the list is still the one it was configured with (see external/meson.build):

    list_files.py ... --write=LIST
        writes the list into the file LIST instead of printing it (configure_file, when Meson configures);
    list_files.py ... --check=LIST --stamp=STAMP --depfile=DEPFILE
        (a custom_target with that depfile) fails with what to do when the files differ from those of LIST, else writes
        STAMP. DEPFILE names the folders that were searched: ninja runs the check again when a file is added to one
        of them or removed (a folder changes then), and not on every build.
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


def searched_folders(pattern):
    """The folders in which a file matching the pattern can appear (absolute)"""
    parts = pattern.split('/')[:-1]
    if '**' in parts:
        # every folder below the part without wildcards
        fixed = parts[:parts.index('**')]
        for i, part in enumerate(fixed):
            if set('*?[') & set(part):
                fixed = fixed[:i]
                break
        folders = [root for root, _, _ in os.walk(os.path.join(*fixed) if fixed else '.')]
    else:
        folders = [p for p in glob.glob(os.path.join(*parts)) if os.path.isdir(p)] if parts else ['.']
    return [os.path.abspath(f) for f in folders]


def check(paths, args):
    with open(args.check, encoding='utf-8') as f:
        configured = set(f.read().splitlines())
    added = sorted(set(paths) - configured)
    removed = sorted(configured - set(paths))
    if added or removed:
        sys.stderr.write('list_files.py: the files of %s have changed since Meson was configured:\n' % args.basedir)
        for path in added:
            sys.stderr.write('    added: %s\n' % path)
        for path in removed:
            sys.stderr.write('    removed: %s\n' % path)
        sys.stderr.write('Run "meson setup --reconfigure BUILDDIR" in the source folder (or touch the meson.build '
                         'which lists them), then build again.\n')
        sys.exit(1)
    with open(args.stamp, 'w', encoding='utf-8') as f:
        f.write('\n'.join(paths) + '\n')


def main():
    parser = argparse.ArgumentParser(allow_abbrev=False)
    parser.add_argument('basedir')
    parser.add_argument('patterns', nargs='*')
    parser.add_argument('--add', action='append', default=[])
    parser.add_argument('--exclude', action='append', default=[])
    parser.add_argument('--allow-empty', action='store_true')
    parser.add_argument('--write')
    parser.add_argument('--check')
    parser.add_argument('--stamp')
    parser.add_argument('--depfile')
    args = parser.parse_intermixed_args()
    if args.check and not (args.stamp and args.depfile):
        parser.error('--check needs --stamp and --depfile')
    # (the paths are given relative to the folder Meson runs the command in, which chdir leaves; the depfile names the
    # stamp as ninja knows it)
    stamp_target = args.stamp
    for name in ('write', 'check', 'stamp', 'depfile'):
        if getattr(args, name):
            setattr(args, name, os.path.abspath(getattr(args, name)))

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
    paths = sorted(result)

    if args.depfile:
        folders = sorted(set(f for pattern in args.patterns for f in searched_folders(pattern)))
        with open(args.depfile, 'w', encoding='utf-8') as f:
            f.write('%s: %s\n' % (stamp_target.replace(' ', '\\ '),
                                  ' '.join(folder.replace(' ', '\\ ') for folder in folders)))
    if args.check:
        check(paths, args)
    elif args.write:
        with open(args.write, 'w', encoding='utf-8') as f:
            f.write('\n'.join(paths) + '\n')
    else:
        for path in paths:
            print(path)


if __name__ == '__main__':
    main()
