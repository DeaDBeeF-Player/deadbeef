#!/bin/bash
# Builds shared/windows/tests/rename_test.c (which includes ../rename.c) with llvm-mingw and runs it under Wine
# (the ApeKitten automation prefix), with a timeout.
# Env: TESTQ_TREE (the tree with ApeKitten's windows-cross), TESTQ_JOB_DIR (output).
# Exit: 0 pass, 1 failed check, 2 hang/timeout, 3 build error.
TREE=${TESTQ_TREE:-/Users/waker/prj/deadbeef-apekitten-windows}
# a queue script is run from a copy: find the sources in the tree then
if [ -n "$TESTQ_TREE" ]; then HERE=$TESTQ_TREE/shared/windows/tests; else HERE=$(cd "$(dirname "$0")" && pwd); fi
OUT=${TESTQ_JOB_DIR:-/tmp}
WC=$TREE/external/ApeKitten/windows-cross
W=$OUT/rename-test-$$
mkdir -p "$W"
"$WC/llvm-mingw/bin/x86_64-w64-mingw32-clang" -Wall -g -O1 -idirafter "$WC/sysroot/ucrt64/include" \
    -o "$W/rename_test.exe" "$HERE/rename_test.c" 2>&1 | tee "$W/build.log"
[ -f "$W/rename_test.exe" ] || exit 3
WINE="$WC/wine-11.23/root/Wine Devel.app/Contents/Resources/wine/bin/wine"
mkdir -p "$WC/wine-11.23/home"
cd "$W" || exit 3
WINEDEBUG=-all WINEDLLOVERRIDES='winedbg.exe,mscoree,mshtml,winemenubuilder.exe=d' HOME="$WC/wine-11.23/home" \
    WINEPREFIX="$WC/wine-11.23/prefix" timeout 180 "$WINE" "$W/rename_test.exe" 2>&1 | tee "$W/run.log"
rc=${PIPESTATUS[0]}
echo "rename_test exit code $rc"
exit $rc
