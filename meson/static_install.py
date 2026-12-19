#!/usr/bin/env python3
"""The last step of "meson install" of a static build.

    static_install.py STATIC_DEPS_LIB BINDIR LIBDIR MAX_GLIBC

Copies the shared libraries of static-deps which the player is shipped with into LIBDIR, then fails when the player or
any installed ".so" needs a newer glibc than MAX_GLIBC.
"""

import glob
import os
import re
import shutil
import subprocess
import sys

LIBRARIES = ['libBlocksRuntime.so*', 'libdispatch.so*', 'libcurl.so*', 'libmbed*.so*']


def copy_libraries(source, destination):
    os.makedirs(destination, exist_ok=True)
    for pattern in LIBRARIES:
        paths = sorted(glob.glob(os.path.join(glob.escape(source), pattern)))
        if not paths:
            sys.exit('static_install.py: no {} in {}'.format(pattern, source))
        for path in paths:
            target = os.path.join(destination, os.path.basename(path))
            if os.path.lexists(target):
                os.remove(target)
            shutil.copy(path, target, follow_symlinks=False) # keeps the version symlinks
            print('Installing {} to {}'.format(path, destination))


def newer_glibc_versions(path, maximum):
    output = subprocess.run(['readelf', '-W', '--dyn-syms', path],
                            check=True, stdout=subprocess.PIPE, universal_newlines=True).stdout
    versions = set(re.findall(r'GLIBC_(\d+(?:\.\d+)+)', output))
    return sorted(version for version in versions if tuple(map(int, version.split('.'))) > maximum)


def main():
    source, bindir, libdir, max_glibc = sys.argv[1:]
    prefix = os.environ['MESON_INSTALL_DESTDIR_PREFIX']
    copy_libraries(source, os.path.join(prefix, libdir))

    paths = [os.path.join(prefix, bindir, 'deadbeef')]
    for folder, _, names in os.walk(os.path.join(prefix, libdir)):
        paths += [os.path.join(folder, name) for name in names if name.endswith('.so')]
    maximum = tuple(map(int, max_glibc.split('.')))
    failed = False
    for path in sorted(paths):
        if os.path.islink(path):
            continue
        versions = newer_glibc_versions(path, maximum)
        if versions:
            print('{} needs glibc newer than {}: {}'.format(path, max_glibc, ', '.join(versions)), file=sys.stderr)
            failed = True
    if failed:
        sys.exit('static_install.py: the glibc check failed')
    print('glibc check: {} files need no more than glibc {}'.format(len(paths), max_glibc))


if __name__ == '__main__':
    main()
