#!/bin/bash
# Builds the tests of shared/windows (rename_test.c, process_test.c and layer_test.c, which include the sources they test)
# with llvm-mingw and runs them under Wine (the ApeKitten automation prefix), with a timeout.
# Usage: run-wine.sh [TEST...], for example "run-wine.sh process_test"; all of them by default.
# Env: TESTQ_TREE (the tree with ApeKitten's windows-cross), WINDOWS_CROSS_DIR (the folder with llvm-mingw and Wine, when
# it is somewhere else), TESTQ_JOB_DIR (output).
# Exit: 0 pass, 1 failed check, 2 hang/timeout, 3 build error.
TREE=${TESTQ_TREE:-/Users/waker/prj/deadbeef-apekitten-windows}
# a queue script is run from a copy: find the sources in the tree then
if [ -n "$TESTQ_TREE" ]; then HERE=$TESTQ_TREE/shared/windows/tests; else HERE=$(cd "$(dirname "$0")" && pwd); fi
OUT=${TESTQ_JOB_DIR:-/tmp}
WC=${WINDOWS_CROSS_DIR:-$TREE/external/ApeKitten/windows-cross}
WINE="$WC/wine-11.23/root/Wine Devel.app/Contents/Resources/wine/bin/wine"
[ $# -gt 0 ] || set -- rename_test process_test layer_test
result=0
for test in "$@"; do
    W=$OUT/$test-$$
    mkdir -p "$W"
    flags=()
    # the flags which Meson gives to the player
    [ "$test" = layer_test ] && flags=(-D_FILE_OFFSET_BITS=64 -include "$HERE/../mingw32_layer.h" -I"$HERE/../include")
    "$WC/llvm-mingw/bin/x86_64-w64-mingw32-clang" -Wall -g -O1 "${flags[@]}" -idirafter "$WC/sysroot/ucrt64/include" \
        -o "$W/$test.exe" "$HERE/$test.c" -lshell32 -lshlwapi 2>&1 | tee "$W/build.log"
    [ -f "$W/$test.exe" ] || exit 3
    mkdir -p "$WC/wine-11.23/home"
    cd "$W" || exit 3
    WINEDEBUG=-all WINEDLLOVERRIDES='winedbg.exe,mscoree,mshtml,winemenubuilder.exe=d' HOME="$WC/wine-11.23/home" \
        WINEPREFIX="$WC/wine-11.23/prefix" timeout 180 "$WINE" "$W/$test.exe" 2>&1 | tee "$W/run.log"
    rc=${PIPESTATUS[0]}
    echo "$test exit code $rc"
    [ "$rc" = 0 ] || result=$rc
done
exit $result
