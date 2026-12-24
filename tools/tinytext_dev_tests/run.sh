#!/bin/sh
# Tests of external/tinytext, for its developers. They are not part of "meson test" or the Xcode tests.
#
#     tools/tinytext_dev_tests/run.sh [folder for the temporary files]
#
# Needs a C compiler with the address sanitizer and gettext (macOS: brew install gettext), which is what the results are
# compared with: every text of every po/*.po file, and the plural forms of every language. On Linux gettext also needs
# the locale en_US.UTF-8 or de_DE.UTF-8 (in a container without locales: localedef, and LOCPATH for its folder).

set -e

HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
SRC="$ROOT/external/tinytext/src"
CC=${CC:-cc}

if [ -n "$1" ]; then
    mkdir -p "$1"
    OUT=$(cd "$1" && pwd)
else
    OUT=$(mktemp -d)
    trap 'rm -rf "$OUT"' EXIT
fi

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

# Build

FLAGS="-std=gnu99 -g -O1 -Wall -Wextra -Wshadow -Wformat=2 -Werror -I$SRC"
SANITIZE="-fsanitize=address,undefined -fno-sanitize-recover=undefined"
$CC $FLAGS $SANITIZE -DTINYTEXT_STATIC "$HERE/tests.c" "$SRC"/*.c $LIBS -o "$OUT/tests"
$CC $FLAGS $SANITIZE -DTINYTEXT_STATIC $INTL_CFLAGS "$HERE/compare_gettext.c" "$SRC"/*.c $INTL_LIBS $LIBS \
    -o "$OUT/compare_gettext"

# The dynamic library exports the public functions and nothing else

$CC $FLAGS -std=c99 -pedantic -fPIC -shared -DTINYTEXT_BUILD "$SRC"/*.c $LIBS -o "$OUT/libtinytext.so"
if [ "$(uname)" = Darwin ]; then
    nm -gU "$OUT/libtinytext.so"
else
    nm -D --defined-only "$OUT/libtinytext.so"
fi | sed 's/.* _*//' | sort > "$OUT/exports"
printf '%s\n' tinytext_get tinytext_get_plural tinytext_init tinytext_init_table tinytext_language > "$OUT/exports.expected"
diff "$OUT/exports.expected" "$OUT/exports"

# Small catalogs for tests.c

po_header() {
    printf 'msgid ""\nmsgstr ""\n"Content-Type: text/plain; charset=UTF-8\\n"\n"Plural-Forms: nplurals=2; plural=(n != 1);\\n"\n\n'
}

for language in de en_GB nb pt pt_BR sr sr@latin zh_CN zh_TW; do
    mkdir -p "$OUT/small/$language/LC_MESSAGES"
    case $language in
        de) open=Öffnen ;;
        nb) open=Åpne ;;
        *) open=$language ;;
    esac
    {
        po_header
        printf 'msgid "Open"\nmsgstr "%s"\n\n' "$open"
        printf 'msgctxt "state"\nmsgid "Open"\nmsgstr "Offen"\n\n'
        printf 'msgid "%%d track"\nmsgid_plural "%%d tracks"\nmsgstr[0] "%%d Titel"\nmsgstr[1] "%%d Titel (mehrere)"\n\n'
        if [ $language = pt ]; then
            printf 'msgid "Only in pt"\nmsgstr "Only in pt: yes"\n\n'
        fi
        printf 'msgid "Not translated"\nmsgstr ""\n\n'
        printf '#, fuzzy\nmsgid "Fuzzy"\nmsgstr "Unsicher"\n'
    } > "$OUT/small/$language.po"
    msgfmt -o "$OUT/small/$language/LC_MESSAGES/lang.mo" "$OUT/small/$language.po"
done
msgfmt --endianness=big -o "$OUT/small/de/LC_MESSAGES/big.mo" "$OUT/small/de.po"

"$OUT/tests" "$OUT/small"

# The same with the catalogs compiled in. Without msgfmt the table is empty, or it is an error

table() {
    python3 "$ROOT/external/tinytext/tools/tinytext_table.py" "$@"
}

table --name small_table -o "$OUT/small_table.c" "$OUT"/small/*.po
$CC $FLAGS $SANITIZE -DTINYTEXT_STATIC -DTEST_TABLE "$HERE/tests.c" "$OUT/small_table.c" "$SRC"/*.c $LIBS -o "$OUT/tests_table"
"$OUT/tests_table" "$OUT/small"

if table --msgfmt no-such-program --name empty_table -o "$OUT/empty_table.c" "$OUT/small/de.po" 2> /dev/null; then
    echo "FAILED: a missing msgfmt is not reported"
    exit 1
fi
table --optional --msgfmt no-such-program --name empty_table -o "$OUT/empty_table.c" "$OUT/small/de.po" 2> /dev/null
$CC $FLAGS -std=c99 -pedantic -DTINYTEXT_STATIC -c "$OUT/empty_table.c" -o "$OUT/empty_table.o"

# The Objective-C macros of CocoaUI, with localization and without it

if [ "$(uname)" = Darwin ]; then
    OBJC_FLAGS="-fobjc-arc -g -Wall -Wextra -Wformat=2 -Werror -DTINYTEXT_STATIC"
    for nls in 1 0; do
        $CC $OBJC_FLAGS -DENABLE_NLS=$nls "$HERE/tests_objc.m" "$SRC"/*.c -framework Foundation -o "$OUT/tests_objc"
        "$OUT/tests_objc" "$OUT/small"
        if $CC $OBJC_FLAGS -DENABLE_NLS=$nls -DWRONG_FORMAT -fsyntax-only "$HERE/tests_objc.m" 2> "$OUT/wrong_format"; then
            echo "FAILED: a wrong argument of a translated format string is not found"
            exit 1
        fi
        grep -q 'Wformat' "$OUT/wrong_format"
    done
fi

# Every language of the player. The msgids come from two complete languages, so that missing translations are compared too

compared=0
for po in "$ROOT"/po/*.po; do
    language=$(basename "$po" .po)
    mkdir -p "$OUT/texts/$language/LC_MESSAGES" "$OUT/plurals/$language/LC_MESSAGES"
    msgfmt -o "$OUT/texts/$language/LC_MESSAGES/test.mo" "$po"

    # the header of the language, and one text with all its plural forms
    plural_po="$OUT/plurals/$language.po"
    awk '/^$/ { exit } { print }' "$po" | grep -v '^#' > "$plural_po"
    forms=$(sed -n 's/.*nplurals=\([0-9]*\).*/\1/p' "$plural_po")
    printf '\nmsgid "item"\nmsgid_plural "items"\n' >> "$plural_po"
    form=0
    while [ $form -lt "$forms" ]; do
        printf 'msgstr[%d] "form %d"\n' $form $form >> "$plural_po"
        form=$((form + 1))
    done
    msgfmt -o "$OUT/plurals/$language/LC_MESSAGES/test.mo" "$plural_po"
done

# all languages as compiled-in tables too
table --name texts_table -o "$OUT/texts_table.c" "$ROOT"/po/*.po
table --name plurals_table -o "$OUT/plurals_table.c" "$OUT"/plurals/*.po
$CC $FLAGS $SANITIZE -DTINYTEXT_STATIC -DTEST_TABLE $INTL_CFLAGS "$HERE/compare_gettext.c" "$OUT/texts_table.c" \
    "$OUT/plurals_table.c" "$SRC"/*.c $INTL_LIBS $LIBS -o "$OUT/compare_gettext_table"

for po in "$ROOT"/po/*.po; do
    language=$(basename "$po" .po)
    for program in compare_gettext compare_gettext_table; do
        "$OUT/$program" texts "$OUT/texts" "$language" "$OUT/texts/$language/LC_MESSAGES/test.mo" \
            "$OUT/texts/de/LC_MESSAGES/test.mo" "$OUT/texts/uk/LC_MESSAGES/test.mo"
        "$OUT/$program" plurals "$OUT/plurals" "$language"
    done
    compared=$((compared + 1))
done
echo "compared with gettext: $compared languages, from files and from tables, no difference"

# Texts of CocoaUI outside of the macros

python3 "$HERE/unwrapped.py"
