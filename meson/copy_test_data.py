#!/usr/bin/env python3
"""Make a fresh working folder for the unit tests, see Tests/meson.build.

    copy_test_data.py TESTS WORKDIR STAMP [--libs DIR]

The tests look for their data in "Tests/" of the current folder, and may write there: the data folders of TESTS are
copied to WORKDIR/Tests. With --libs, WORKDIR/lib gets links to the libraries of DIR (a static-deps folder) which the
tests are run with: all but the C++ library, which is older there than the toolchain's.
"""

import argparse
import os
import shutil


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('tests')
    parser.add_argument('workdir')
    parser.add_argument('stamp')
    parser.add_argument('--libs')
    args = parser.parse_args()

    shutil.rmtree(args.workdir, ignore_errors=True)
    for name in ['TestData', 'PresetManagerData']:
        shutil.copytree(os.path.join(args.tests, name), os.path.join(args.workdir, 'Tests', name), symlinks=True)

    if args.libs:
        libdir = os.path.join(args.workdir, 'lib')
        os.makedirs(libdir)
        for name in os.listdir(args.libs):
            if '.so' in name and 'c++' not in name:
                os.symlink(os.path.abspath(os.path.join(args.libs, name)), os.path.join(libdir, name))

    with open(args.stamp, 'w'):
        pass


if __name__ == '__main__':
    main()
