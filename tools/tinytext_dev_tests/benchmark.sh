#!/bin/sh
# Compares the speed of external/tinytext with that of gettext, with the translations of the player. The same needs as
# run.sh, but without the sanitizer.
#
#     tools/tinytext_dev_tests/benchmark.sh

set -e

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
SRC="$ROOT/external/tinytext/src"
CC=${CC:-cc}
OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

INTL_CFLAGS=
INTL_LIBS=
# what tinytext itself needs
LIBS=
if [ "$(uname)" = Darwin ]; then
    PREFIX=$(brew --prefix gettext)
    PATH="$PREFIX/bin:$PATH"
    INTL_CFLAGS="-I$PREFIX/include"
    INTL_LIBS="-L$PREFIX/lib -lintl"
    LIBS="-framework CoreFoundation"
fi

# tinytext is a dynamic library here, as it is in the player
FLAGS="-std=gnu99 -O2 -Wall -Wextra -Werror -I$SRC"
$CC $FLAGS -fPIC -shared -DTINYTEXT_BUILD "$SRC"/*.c $LIBS -o "$OUT/libtinytext.so"
$CC $FLAGS $INTL_CFLAGS "$HERE/benchmark.c" "$OUT/libtinytext.so" $INTL_LIBS -lpthread -Wl,-rpath,"$OUT" -o "$OUT/benchmark"

for language in de pt pt_BR uk; do
    mkdir -p "$OUT/locale/$language/LC_MESSAGES"
    {
        cat "$ROOT/po/$language.po"
        printf '\nmsgid "item"\nmsgid_plural "items"\nmsgstr[0] "form 0"\nmsgstr[1] "form 1"\n'
        if [ $language = uk ]; then
            printf 'msgstr[2] "form 2"\n'
        fi
    } > "$OUT/$language.po"
    msgfmt -o "$OUT/locale/$language/LC_MESSAGES/test.mo" "$OUT/$language.po"
done

"$OUT/benchmark" "$OUT/locale" "$OUT/locale/de/LC_MESSAGES/test.mo"
