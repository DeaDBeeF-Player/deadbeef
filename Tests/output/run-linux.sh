#!/bin/bash
# Builds output_format_test.c for the ALSA and the PulseAudio output plugin, and runs both (Linux only).
#
#   Tests/output/run-linux.sh [ALSA_SOURCE [PULSE_SOURCE]]     (default: the plugins of this source folder)
#
# CC: the compiler (default: cc). CFLAGS, LDFLAGS: for headers and libraries in other places, such as static-deps.
# TESTS: the tests to run, see output_format_test.c (default: all).
# With "-fsanitize=thread" in CFLAGS and LDFLAGS the thread sanitizer also reports locks which are taken in both orders.
#
# Exit: 0 pass, 1 a test failed, 3 build error.
set -u

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
alsa=${1:-$repo/plugins/alsa/alsa.c}
pulse=${2:-$repo/plugins/pulse/pulse.c}
all_tests=${TESTS:-format early locked restart join fallback buffer switch}

work=$(mktemp -d) || exit 3
trap 'rm -rf "$work"' EXIT

build() { # NAME SOURCE FLAGS...
    local name=$1 source=$2
    shift 2
    # shellcheck disable=SC2086
    ${CC:-cc} -std=gnu99 -g -O1 -I"$repo/include" ${CFLAGS:-} -DPLUGIN_SOURCE="\"$source\"" \
        -o "$work/$name" "$here/output_format_test.c" ${LDFLAGS:-} "$@" -lpthread || exit 3
}

build alsa "$alsa" "$repo/plugins/alsa/alsaformat.c" -lasound
build pulse "$pulse" -DTEST_PULSE -lpulse-simple -lpulse

rc=0
for name in alsa pulse; do
    tests=$all_tests
    [ $name = alsa ] && tests=${tests//buffer/} && tests=${tests//switch/}
    [ $name = pulse ] && tests=${tests//fallback/}
    # at the same time: they wait nearly all the time
    for t in $tests; do
        { timeout 90 "$work/$name" "$t" > "$work/$name-$t.log" 2>&1; echo $? > "$work/$name-$t.rc"; } &
    done
    wait
    for t in $tests; do
        echo "--- $name $t"
        # the plugins print what the device refuses: only the results are shown
        grep -E '^(FAIL|HANG)|^SUMMARY: ThreadSanitizer|threads started|failed checks|plays lost|slowest|of 20 stops|^the end of|^two tracks|^a (stop|track|short track)' "$work/$name-$t.log" |
            sort | uniq -c | sort -k2 | head -20
        res=$(cat "$work/$name-$t.rc")
        echo "$name $t: exit status $res"
        [ "$res" = 0 ] || rc=1
    done
done
exit $rc
