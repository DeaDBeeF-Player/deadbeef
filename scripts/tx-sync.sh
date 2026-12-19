#!/bin/bash

set -e

# Usage: scripts/tx-sync.sh [Meson build folder, default "build"; it is set up if needed]
builddir=${1:-build}

# meson setup remembers where it found the gettext tools
export PATH="/usr/local/opt/gettext/bin:$PATH"

# Generate langnames.h based on LANGNAMES
sh ./scripts/gen_langnames.sh plugins/gtkui/langnames.h

# Regenerate translation/plugins.c and po/POTFILES.in, then po/deadbeef.pot, and merge it into po/*.po
python3 ./scripts/i18n_sources.py update
if [[ ! -f $builddir/build.ninja ]]; then
    CC=clang CXX=clang++ OBJC=clang meson setup "$builddir"
fi
meson compile -C "$builddir" deadbeef-update-po
tx push -s
tx pull -a -f

while read i; do
    po=po/$i.po
    if ! [[ $(git diff $po | grep '+msgstr') ]]; then
        echo $i unmodified
        git checkout HEAD po/$i.po
    fi
done <po/LINGUAS
