#!/usr/bin/env python3
"""Checks that binaries of the static Linux build load on old distributions.

    symbol_versions.py [--reference=LIBRARY]... [--max=PREFIX_VERSION]... FILE_OR_FOLDER...

Fails when a program or a shared library (in folders: every *.so*) needs a symbol of glibc, libgcc or libstdc++ which is
newer than the newest version allowed for it, for example --max=GLIBC_2.17.

A binary only says which version of a symbol it needs when it's linked to the library which has the symbol. A plugin which
isn't linked to libstdc++, and gets it from the player, needs symbols without versions; the dynamic linker only fails when
the plugin is loaded, on a system without them. Such symbols are looked up in the --reference libraries: those of the
compiler which made the binaries. When they have a symbol, its version there counts.
"""

import argparse
import os
import re
import subprocess
import sys

SHARED_LIBRARY = re.compile(r'\.so(\.\d+)*$')
# "GLIBC_2.17", "GLIBCXX_3.4.21", "CXXABI_1.3", "GCC_3.0"; the versions without a number, such as CXXABI_TM_1, are old
VERSION = re.compile(r'^([A-Z]+)_(\d+(?:\.\d+)+)$')


def parse_symbols(output):
    """The output of readelf -W --dyn-syms: a list of (name, version or None, is defined, is weak)"""
    symbols = []
    for line in output.splitlines():
        # Num: Value Size Type Bind Vis Ndx Name[@VERSION|@@VERSION] [(number of the version)]
        fields = line.split()
        if len(fields) < 8 or not re.match(r'^\d+:$', fields[0]):
            continue
        # some symbols have more between Vis and Ndx: "[<other>: 88]" or "[VARIANT_PCS]"
        match = re.match(r'.*?\s(?:DEFAULT|HIDDEN|INTERNAL|PROTECTED)\s+(?:\[.*?\]\s+)?(\S+)\s+(\S+)', line)
        if not match:
            continue
        name, _, version = match.group(2).partition('@')
        symbols.append((name, version.lstrip('@') or None, match.group(1) != 'UND', fields[4] == 'WEAK'))
    return symbols


def read_symbols(path):
    # the C locale, because the output of readelf is translated
    output = subprocess.run(['readelf', '-W', '--dyn-syms', path], check=True, stdout=subprocess.PIPE,
                            universal_newlines=True, env=dict(os.environ, LC_ALL='C')).stdout
    return parse_symbols(output)


def parse_version(text):
    """("GLIBC", (2, 17)), or None for a version without a number"""
    match = VERSION.match(text or '')
    return (match.group(1), tuple(map(int, match.group(2).split('.')))) if match else None


def symbol_versions(libraries):
    """The versions of the symbols which the reference libraries (lists of symbols) have: the oldest one of each, since a
    symbol without a version is satisfied by any of them."""
    versions = {}
    for symbols in libraries:
        for name, version, is_defined, _ in symbols:
            parsed = parse_version(version)
            if is_defined and parsed and (name not in versions or parsed[1] < parse_version(versions[name])[1]):
                versions[name] = version
    return versions


def newer_symbols(symbols, reference, maximum):
    """The needed symbols (name, version) which are newer than maximum allows: {"GLIBC": (2, 17), ...}"""
    result = []
    for name, version, is_defined, is_weak in symbols:
        if is_defined:
            continue
        if version is None and not is_weak: # the dynamic linker ignores a missing weak symbol
            version = reference.get(name)
        parsed = parse_version(version)
        if parsed and parsed[0] in maximum and parsed[1] > maximum[parsed[0]]:
            result.append((name, version))
    return sorted(result)


def find_binaries(paths):
    binaries = []
    for path in paths:
        if not os.path.isdir(path):
            binaries.append(path)
            continue
        for folder, _, names in os.walk(path):
            binaries += [os.path.join(folder, name) for name in names if SHARED_LIBRARY.search(name)]
    return sorted(path for path in binaries if not os.path.islink(path))


def check(paths, references, limits):
    """Prints what is too new. Returns whether everything is fine."""
    maximum = {}
    for limit in limits:
        parsed = parse_version(limit)
        if not parsed:
            sys.exit('symbol_versions.py: not a version: ' + limit)
        maximum[parsed[0]] = parsed[1]
    libraries = [read_symbols(path) for path in references]
    for path, symbols in zip(references, libraries):
        if not any(parse_version(symbol[1]) for symbol in symbols):
            sys.exit('symbol_versions.py: no symbols with versions in ' + path)
    reference = symbol_versions(libraries)

    binaries = find_binaries(paths)
    if not binaries:
        sys.exit('symbol_versions.py: nothing to check in ' + ' '.join(paths))
    is_ok = True
    for path in binaries:
        for name, version in newer_symbols(read_symbols(path), reference, maximum):
            print('{} needs {} of {}'.format(path, name, version), file=sys.stderr)
            is_ok = False
    if is_ok:
        print('Symbol versions: {} files need nothing newer than {}'.format(len(binaries), ', '.join(limits)))
    else:
        print('The newest versions allowed are {}'.format(', '.join(limits)), file=sys.stderr)
    return is_ok


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--reference', action='append', default=[])
    parser.add_argument('--max', action='append', default=[], required=True)
    parser.add_argument('paths', nargs='+')
    args = parser.parse_args()
    if not check(args.paths, args.reference, args.max):
        sys.exit(1)


if __name__ == '__main__':
    main()
