#!/bin/bash
# Builds output_format_test.c for the ALSA and the PulseAudio output plugin, and runs both (Linux only).
#
#   Tests/output/run-linux.sh [ALSA_SOURCE [PULSE_SOURCE]]     (default: the plugins of this source folder)
#
# CC: the compiler (default: cc). CFLAGS, LDFLAGS: for headers and libraries in other places, such as static-deps.
#
# Exit: 0 pass, 1 a test failed, 3 build error.
set -u

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
alsa=${1:-$repo/plugins/alsa/alsa.c}
pulse=${2:-$repo/plugins/pulse/pulse.c}

work=$(mktemp -d) || exit 3
trap 'rm -rf "$work"' EXIT

build() { # NAME SOURCE FLAGS...
    local name=$1 source=$2
    shift 2
    # shellcheck disable=SC2086
    ${CC:-cc} -std=gnu99 -g -O1 -I"$repo/include" ${CFLAGS:-} -DPLUGIN_SOURCE="\"$source\"" \
        -o "$work/$name" "$here/output_format_test.c" ${LDFLAGS:-} "$@" -lpthread || exit 3
}

build alsa "$alsa" -lasound
build pulse "$pulse" -DTEST_PULSE -lpulse-simple -lpulse

rc=0
for name in alsa pulse; do
    # the plugins print what the device refuses: only the results are shown
    timeout 90 "$work/$name" > "$work/$name.log" 2>&1
    res=$?
    grep -E '^(FAIL|HANG)|threads started|failed checks' "$work/$name.log"
    echo "$name: exit status $res"
    [ $res = 0 ] || rc=1
done
exit $rc
