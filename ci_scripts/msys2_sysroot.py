#!/usr/bin/env python3
"""Extract MSYS2 ucrt64 packages, with all their dependencies, into a sysroot directory.

This allows cross-compiling the Windows build on a non-Windows host (see ci_scripts/build.sh),
without having MSYS2 installed.

usage: msys2_sysroot.py CACHE_DIR SYSROOT_DIR PACKAGE [PACKAGE...]

Package names are given without the "mingw-w64-ucrt-x86_64-" prefix.
The resulting layout is SYSROOT_DIR/ucrt64/{bin,include,lib,share}.
"""

import os
import re
import subprocess
import sys
import urllib.request

BASE_URL = "https://repo.msys2.org/mingw/ucrt64/"
PREFIX = "mingw-w64-ucrt-x86_64-"

# Packages which are provided by the cross toolchain (llvm-mingw) or by the host
SKIP = {
    PREFIX + name
    for name in (
        "headers-git",
        "crt-git",
        "gcc",
        "gcc-libc",
        "binutils",
        "pkgconf",
        "pkg-config",
        "winpthreads-git",
        "winstorecompat-git",
        "libmangle-git",
        "tools-git",
    )
}


def parse_desc(text):
    sections = {}
    current = None
    for line in text.splitlines():
        if line.startswith("%") and line.endswith("%"):
            current = line.strip("%")
            sections[current] = []
        elif line and current:
            sections[current].append(line)
    return sections


def strip_version(dep):
    return re.split(r"[<>=]", dep)[0]


def load_db(cache_dir):
    db_file = os.path.join(cache_dir, "ucrt64.db")
    db_dir = os.path.join(cache_dir, "ucrt64.db.d")
    urllib.request.urlretrieve(BASE_URL + "ucrt64.db", db_file)
    os.makedirs(db_dir, exist_ok=True)
    subprocess.check_call(["tar", "xf", db_file, "-C", db_dir])

    packages = {}
    provides = {}
    for root, _dirs, files in os.walk(db_dir):
        if "desc" not in files:
            continue
        with open(os.path.join(root, "desc"), encoding="utf-8") as f:
            sections = parse_desc(f.read())
        name = sections["NAME"][0]
        packages[name] = {
            "file": sections["FILENAME"][0],
            "depends": [strip_version(d) for d in sections.get("DEPENDS", [])],
        }
        provides[name] = name
        for p in sections.get("PROVIDES", []):
            provides.setdefault(strip_version(p), name)
    return packages, provides


def resolve(wanted, packages, provides):
    result = []
    stack = list(wanted)
    while stack:
        name = provides.get(stack.pop(), None) or ""
        if not name or name in result or name in SKIP:
            continue
        if name not in packages:
            print("warning: unknown package", name, file=sys.stderr)
            continue
        result.append(name)
        stack.extend(packages[name]["depends"])
    return sorted(result)


def main():
    if len(sys.argv) < 4:
        print(__doc__)
        return 1
    cache_dir, sysroot_dir = sys.argv[1:3]
    wanted = [PREFIX + p for p in sys.argv[3:]]

    os.makedirs(cache_dir, exist_ok=True)
    os.makedirs(sysroot_dir, exist_ok=True)

    packages, provides = load_db(cache_dir)
    names = resolve(wanted, packages, provides)
    print(f"{len(names)} packages")

    for name in names:
        file_name = packages[name]["file"]
        path = os.path.join(cache_dir, file_name)
        if not os.path.exists(path):
            urllib.request.urlretrieve(BASE_URL + file_name, path)
        subprocess.check_call(
            [
                "tar",
                "xf",
                path,
                "-C",
                sysroot_dir,
                "--exclude=.BUILDINFO",
                "--exclude=.MTREE",
                "--exclude=.PKGINFO",
                "--exclude=.INSTALL",
            ]
        )

    with open(os.path.join(sysroot_dir, "packages.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(names) + "\n")
    return 0


sys.exit(main())
