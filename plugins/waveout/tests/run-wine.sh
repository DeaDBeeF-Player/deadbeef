#!/bin/bash
# Builds plugins/waveout/tests/waveout_test.c with llvm-mingw and runs it under Wine.
#
#   plugins/waveout/tests/run-wine.sh [PLUGIN_SOURCE]     (default: the waveout.c of this source folder)
#
# WINDOWS_CROSS_DIR: the folder with llvm-mingw (default: windows-cross in the root of the source folder, as in
#   scripts/setup_windows_cross.sh).
# WINE: the wine program (default: a wine-*/root/*.app in WINDOWS_CROSS_DIR, else the installed wine).
#
# The test runs in a new Wine prefix, which is deleted afterwards. It has an empty home, so that Wine links none of the
# user's folders (desktop, documents, trash) into it, and its only drives are C: and the folder of the test.
#
# Exit: 0 pass, 1 failed check, 2 hang, 3 build or setup error, 77 skipped (no wave output device), 124 timeout.
set -u

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../../.." && pwd)
src=${1:-$here/../waveout.c}
cross=${WINDOWS_CROSS_DIR:-$repo/windows-cross}

die() {
    echo "run-wine.sh: $*" >&2
    exit 3
}

[ -f "$src" ] || die "no plugin source: $src"
cc=$cross/llvm-mingw/bin/x86_64-w64-mingw32-clang
[ -x "$cc" ] || die "no llvm-mingw in $cross: run scripts/setup_windows_cross.sh, or set WINDOWS_CROSS_DIR"

wine=${WINE:-}
if [ -z "$wine" ]; then
    for w in "$cross"/wine-*/root/*.app/Contents/Resources/wine/bin/wine; do
        [ -x "$w" ] && wine=$w
    done
fi
[ -n "$wine" ] || wine=wine
wine=$(command -v "$wine") || die "no wine in $cross or on the PATH: install it, or set WINE"
wineserver=$(dirname "$wine")/wineserver
[ -x "$wineserver" ] || wineserver=$(command -v wineserver) || die "no wineserver next to $wine or on the PATH"

work=$(mktemp -d "${TMPDIR:-/tmp}/waveout-test.XXXXXX") || die "cannot create a temporary folder"
work=$(cd "$work" && pwd -P)
mkdir -p "$work/home" "$work/run" "$work/plugin/tests"

export HOME="$work/home" WINEPREFIX="$work/prefix" WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
export WINEDLLOVERRIDES='winedbg.exe,mscoree,mshtml,winemenubuilder.exe=d'

cleanup() {
    [ -d "$WINEPREFIX" ] && "$wineserver" -k 2> /dev/null
    rm -rf "$work"
}
trap cleanup EXIT

# (macOS has no timeout program; the test has a watchdog of its own)
limit=()
command -v timeout > /dev/null && limit=(timeout 120)

# the test includes "../waveout.c": it gets a copy of the source to test
cp "$src" "$work/plugin/waveout.c"
cp "$here/waveout_test.c" "$work/plugin/tests/"
"$cc" -Wall -g -O1 -I"$repo/include" -o "$work/run/waveout_test.exe" "$work/plugin/tests/waveout_test.c" \
    -lwinmm -lksuser -lpthread || die "the test does not compile"

${limit[@]+"${limit[@]}"} "$wine" wineboot -i > /dev/null 2>&1 || die "cannot create a Wine prefix"
${limit[@]+"${limit[@]}"} "$wineserver" -w
# Wine maps Z: to the root of the file system
for drive in "$WINEPREFIX"/dosdevices/[abd-z]:; do
    [ -L "$drive" ] && rm "$drive"
done
ln -s "$work/run" "$WINEPREFIX/dosdevices/z:"

cd "$work/run" || die "no folder $work/run"
${limit[@]+"${limit[@]}"} "$wine" waveout_test.exe
rc=$?
echo "waveout_test exit code $rc"
exit $rc
