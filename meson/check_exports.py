#!/usr/bin/env python3
"""Test: a shared library doesn't export any of the given symbols.

Usage: check_exports.py NM LIBRARY SYMBOL...

The libraries of the system use such symbols of ours instead of their own, for example libpng those of a static zlib.
"""

import subprocess
import sys

nm, library, *forbidden = sys.argv[1:]
lines = subprocess.run([nm, '-D', '--defined-only', library], check=True, stdout=subprocess.PIPE,
                       universal_newlines=True).stdout.splitlines()
# ADDRESS TYPE NAME[@VERSION]
exported = {line.split()[-1].split('@')[0] for line in lines if line.strip()}
if not exported:
    sys.exit(f'{library}: no exported symbols found')
found = sorted(exported.intersection(forbidden))
if found:
    sys.exit(f'{library} exports {", ".join(found)}')
