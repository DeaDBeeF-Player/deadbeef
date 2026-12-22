#!/bin/bash
# Builds plugins/waveout/tests/waveout_test.c with llvm-mingw and runs it under Wine (the ApeKitten automation prefix),
# with a timeout. Usage: run-wine.sh [PLUGIN_SOURCE]   (default: ../waveout.c next to this script)
# Env: TESTQ_TREE (the tree with ApeKitten's windows-cross), TESTQ_JOB_DIR (output).
# Exit: 0 pass, 1 failed check, 2 hang/timeout, 77 skipped (no wave output device under Wine), 3 build error.
TREE=${TESTQ_TREE:-/Users/waker/prj/deadbeef-apekitten-windows}
# a queue script is run from a copy: find the sources in the tree then
if [ -n "$TESTQ_TREE" ]; then HERE=$TESTQ_TREE/plugins/waveout/tests; else HERE=$(cd "$(dirname "$0")" && pwd); fi
SRC=${1:-$HERE/../waveout.c}
OUT=${TESTQ_JOB_DIR:-/tmp}
WC=$TREE/external/ApeKitten/windows-cross
W=$OUT/waveout-test-$$
mkdir -p "$W"
# the test includes "../waveout.c": give it a copy of the plugin source to test
mkdir -p "$W/plugin/test"
cp "$SRC" "$W/plugin/waveout.c"
cp "$HERE/waveout_test.c" "$W/plugin/test/"
"$WC/llvm-mingw/bin/x86_64-w64-mingw32-clang" -Wall -g -O1 -I"$HERE/../../../include" -idirafter "$WC/sysroot/ucrt64/include" \
    -o "$W/waveout_test.exe" "$W/plugin/test/waveout_test.c" -lwinmm -lksuser -lpthread 2>&1 | tee "$W/build.log"
[ -f "$W/waveout_test.exe" ] || exit 3
WINE="$WC/wine-11.23/root/Wine Devel.app/Contents/Resources/wine/bin/wine"
mkdir -p "$WC/wine-11.23/home"
cd "$W" || exit 3
WINEDEBUG=-all WINEDLLOVERRIDES='winedbg.exe,mscoree,mshtml,winemenubuilder.exe=d' HOME="$WC/wine-11.23/home" \
    WINEPREFIX="$WC/wine-11.23/prefix" timeout 120 "$WINE" "$W/waveout_test.exe" 2>&1 | tee "$W/run.log"
rc=${PIPESTATUS[0]}
echo "waveout_test exit code $rc"
exit $rc
