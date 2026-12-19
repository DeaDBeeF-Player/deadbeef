#!/usr/bin/env python3
"""Dist script of "meson dist": removes from the source tarball what must not be in it.

meson dist takes everything committed, and the submodules which are checked out. osx/deps (the prebuilt dependencies
of the macOS build, large) is left out whether it is checked out or not.
"""

import os
import shutil

path = os.path.join(os.environ['MESON_DIST_ROOT'], 'osx', 'deps')
if os.path.isdir(path):
    shutil.rmtree(path)
