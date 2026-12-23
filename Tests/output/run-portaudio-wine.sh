#!/bin/bash
# Builds portaudio_test.c for the PortAudio output plugin with llvm-mingw, and runs it under Wine.
#
#   Tests/output/run-portaudio-wine.sh [PLUGIN_SOURCE]     (default: the plugin of this source folder)
#
# WINDOWS_CROSS_DIR: the folder with llvm-mingw and the sysroot (default: windows-cross in the root of the source
#   folder, as in scripts/setup_windows_cross.sh).
# WINE: the wine program (default: the installed wine).
# OUT: an existing folder for portaudio_test.exe and its libraries: only build it, to run it in another way.
#
# The test runs in a new Wine prefix, which is deleted afterwards. It has an empty home, so that Wine links none of the
# user's folders (desktop, documents, trash) into it, and its only drives are C: and the folder of the test.
#
# Exit: 0 pass, 1 failed check, 2 hang, 3 build or setup error, 77 skipped (no output device).
set -u

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
src=${1:-$repo/plugins/portaudio/portaudio.c}
cross=${WINDOWS_CROSS_DIR:-$repo/windows-cross}
root=$cross/sysroot/ucrt64
cc=$cross/llvm-mingw/bin/x86_64-w64-mingw32-clang

die() {
    echo "run-portaudio-wine.sh: $*" >&2
    exit 3
}

[ -f "$src" ] || die "no plugin source: $src"
[ -x "$cc" ] || die "no llvm-mingw in $cross: run scripts/setup_windows_cross.sh, or set WINDOWS_CROSS_DIR"

build() { # FOLDER
    "$cc" -std=gnu99 -fblocks -g -O1 -w -I"$repo/include" -I"$repo/shared/windows/include" -idirafter "$root/include" -DPLUGIN_SOURCE="\"$src\"" \
        -o "$1/portaudio_test.exe" "$here/portaudio_test.c" \
        "$root/lib/libportaudio.dll.a" "$root/lib/libdispatch.dll.a" "$root/lib/libBlocksRuntime.dll.a" -lpthread ||
        die "the test does not compile"
    for dll in libportaudio libdispatch libBlocksRuntime libwinpthread-1; do
        cp "$root/bin/$dll.dll" "$1/" || die "no $dll.dll in the sysroot"
    done
}

if [ -n "${OUT:-}" ]; then
    build "$OUT"
    exit 0
fi

wine=$(command -v "${WINE:-wine}") || die "no wine on the PATH: install it, or set WINE"
wineserver=$(dirname "$wine")/wineserver
[ -x "$wineserver" ] || wineserver=$(command -v wineserver) || die "no wineserver next to $wine or on the PATH"

work=$(mktemp -d "${TMPDIR:-/tmp}/portaudio-test.XXXXXX") || die "cannot create a temporary folder"
work=$(cd "$work" && pwd -P)
mkdir -p "$work/home" "$work/run"

export HOME="$work/home" WINEPREFIX="$work/prefix" WINEDEBUG=-all MVK_CONFIG_LOG_LEVEL=0
export WINEDLLOVERRIDES='winedbg.exe,mscoree,mshtml,winemenubuilder.exe=d'

cleanup() {
    [ -d "$WINEPREFIX" ] && "$wineserver" -k 2> /dev/null
    rm -rf "$work"
}
trap cleanup EXIT

build "$work/run"

"$wine" wineboot -i > /dev/null 2>&1 || die "cannot create a Wine prefix"
"$wineserver" -w
# Wine maps Z: to the root of the file system
for drive in "$WINEPREFIX"/dosdevices/[abd-z]:; do
    [ -L "$drive" ] && rm "$drive"
done
ln -s "$work/run" "$WINEPREFIX/dosdevices/z:"

cd "$work/run" || die "no folder $work/run"
"$wine" portaudio_test.exe
rc=$?
echo "portaudio_test exit code $rc"
exit $rc
