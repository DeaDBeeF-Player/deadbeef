#!/usr/bin/env python3
"""Checks that all libraries which the programs and plugins of a macOS app need are in the app or belong to the system.

    scripts/check_library_paths.py DeaDBeeF.app

A library with a path of the computer where it was built works only there: the plugin doesn't load on others.
"""

import os
import struct
import sys

SYSTEM = ('/usr/lib/', '/System/')
ARCHITECTURES = {0x01000007: 'x86_64', 0x0100000c: 'arm64'}
LOAD_DYLIB, LOAD_WEAK_DYLIB, REEXPORT_DYLIB, LOAD_UPWARD_DYLIB = 0xc, 0x80000018, 0x8000001f, 0x80000023
RPATH = 0x8000001c


def slices(data):
    """Returns the Mach-O files in a file: pairs of an architecture and an offset."""
    if data[:4] == b'\xcf\xfa\xed\xfe':
        return [(struct.unpack_from('<I', data, 4)[0], 0)]
    if data[:4] == b'\xca\xfe\xba\xbe' and len(data) > 8:
        count = struct.unpack_from('>I', data, 4)[0]
        found = [struct.unpack_from('>5I', data, 8 + 20 * i) for i in range(count)]
        return [(entry[0], entry[2]) for entry in found]
    return []


def paths(data, offset):
    """Returns the needed libraries (pairs of a path and whether it is optional) and the rpaths."""
    libraries, rpaths = [], []
    position = offset + 32
    for _ in range(struct.unpack_from('<I', data, offset + 16)[0]):
        command, size = struct.unpack_from('<2I', data, position)
        if command in (LOAD_DYLIB, LOAD_WEAK_DYLIB, REEXPORT_DYLIB, LOAD_UPWARD_DYLIB, RPATH):
            start = position + struct.unpack_from('<I', data, position + 8)[0]
            path = data[start:position + size].split(b'\0')[0].decode()
            if command == RPATH:
                rpaths.append(path)
            else:
                libraries.append((path, command == LOAD_WEAK_DYLIB))
        position += size
    return libraries, rpaths


def check(app):
    contents = os.path.join(app, 'Contents')
    programs = os.path.join(contents, 'MacOS')
    files = {}
    for folder, _, names in os.walk(contents):
        for name in names:
            path = os.path.join(folder, name)
            if not os.path.islink(path):
                with open(path, 'rb') as f:
                    data = f.read()
                for cpu, offset in slices(data):
                    files[path, ARCHITECTURES.get(cpu, hex(cpu))] = paths(data, offset)

    program_rpaths = {}
    for (path, arch), (_, rpaths) in files.items():
        if os.path.dirname(path) == programs:
            program_rpaths.setdefault(arch, []).extend(rpaths)

    errors = []
    for (path, arch), (libraries, rpaths) in sorted(files.items()):
        def expand(name):
            return (name.replace('@executable_path', programs)
                    .replace('@loader_path', os.path.dirname(path)))

        for library, optional in libraries:
            if library.startswith('@rpath/'):
                places = [expand(rpath) + library[len('@rpath'):] for rpath in rpaths + program_rpaths.get(arch, [])]
            else:
                places = [expand(library)]
            inside = os.path.abspath(contents) + os.sep
            if not optional and not any(place.startswith(SYSTEM) or
                                        (os.path.abspath(place).startswith(inside) and os.path.exists(place))
                                        for place in places):
                errors.append('%s (%s) needs %s' % (os.path.relpath(path, app), arch, library))
    return len(files), errors


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    count, errors = check(sys.argv[1])
    if not count:
        sys.exit('%s: no programs or libraries found' % sys.argv[1])
    for error in errors:
        print('%s, which is neither in the app nor of the system' % error)
    if errors:
        sys.exit(1)
    print('%s: all libraries are found (%d checked)' % (sys.argv[1], count))


if __name__ == '__main__':
    main()
