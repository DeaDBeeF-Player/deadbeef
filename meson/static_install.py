#!/usr/bin/env python3
"""The last step of "meson install" of a static build.

    static_install.py STATIC_DEPS_LIB BINDIR LIBDIR LIBSTDCXX MAX_VERSION...

Copies the shared libraries of static-deps which the player is shipped with into LIBDIR, then fails when the player, a
plugin or an installed library needs newer symbols of glibc, libgcc or libstdc++ than the MAX_VERSIONs, such as
GLIBC_2.17. LIBSTDCXX is the libstdc++.so.6 of the compiler, see symbol_versions.py.
"""

import glob
import os
import shutil
import sys

sys.dont_write_bytecode = True  # no __pycache__ in the source folder
import symbol_versions

LIBRARIES = ['libBlocksRuntime.so', 'libdispatch.so', 'libcurl.so', 'libmbedtls.so', 'libmbedx509.so']
# The cryptographic library of mbedTLS: its name since 4.0, and before. 4.0 has a copy with the old name, which nothing
# is linked to.
CRYPTO_LIBRARIES = ['libtfpsacrypto.so', 'libmbedcrypto.so']


def find_library(source, name):
    """The library and its version symlinks: libcurl.so, libcurl.so.4, libcurl.so.4.8.0"""
    return sorted(glob.glob(os.path.join(glob.escape(source), name + '*')))


def find_libraries(source):
    """The paths of all libraries which the player is shipped with"""
    result = []
    for names in [[name] for name in LIBRARIES] + [CRYPTO_LIBRARIES]:
        paths = next(filter(None, (find_library(source, name) for name in names)), None)
        if not paths:
            sys.exit('static_install.py: no {} in {}'.format(' or '.join(names), source))
        result += paths
    return result


def copy_libraries(source, destination):
    os.makedirs(destination, exist_ok=True)
    for path in find_libraries(source):
        target = os.path.join(destination, os.path.basename(path))
        if os.path.lexists(target):
            os.remove(target)
        shutil.copy(path, target, follow_symlinks=False) # keeps the version symlinks
        print('Installing {} to {}'.format(path, destination))


def main():
    source, bindir, libdir, libstdcxx, *limits = sys.argv[1:]
    prefix = os.environ['MESON_INSTALL_DESTDIR_PREFIX']
    copy_libraries(source, os.path.join(prefix, libdir))
    if not symbol_versions.check([os.path.join(prefix, bindir, 'deadbeef'), os.path.join(prefix, libdir)], [libstdcxx],
                                 limits):
        sys.exit('static_install.py: the package would not work on old distributions')


if __name__ == '__main__':
    main()
