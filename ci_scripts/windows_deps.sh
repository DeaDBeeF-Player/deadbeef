#!/bin/bash
# Installs FFmpeg and libcurl for Windows into the sysroot of the Windows cross build: headers, import libraries and
# pkg-config files (include/, lib/) and the DLLs (bin/), which scripts/windows_postbuild.sh copies into the package.
#
# Both are small prebuilt libraries, made by https://github.com/DeaDBeeF-Player/ddb-windows-deps. The GitHub workflows
# download its artifacts into windows-deps-dl/ (dawidd6/action-download-artifact). They replace the MSYS2 packages, which
# pull in about 80 DLLs for ffmpeg (librsvg, cairo, pango, x264, ...) and 12 for curl (OpenSSL, HTTP/2, HTTP/3, SSH, ...).
#
#   ci_scripts/windows_deps.sh [folder]
#
# The folder has ddb-ffmpeg-windows-latest.zip and ddb-curl-windows-latest.zip; without an argument it's
# $WINDOWS_DEPS_DIR, or windows-deps-dl/. The files have the names of the artifacts, and they are the zips built by
# ddb-windows-deps (which unpack to a folder like curl-<version>-windows-x86_64/), not the artifact containers of GitHub:
# extract those first if they were not extracted by the download.
# Expects the environment of ci_scripts/windows_cross_env.sh (WINDOWS_CROSS_SYSROOT).
set -e

if [ -z "$WINDOWS_CROSS_SYSROOT" ]; then
    echo "WINDOWS_CROSS_SYSROOT must be set, see ci_scripts/windows_cross_env.sh" >&2
    exit 1
fi

dir="${1:-${WINDOWS_DEPS_DIR:-windows-deps-dl}}"
for name in ffmpeg curl; do
    if [ ! -f "$dir/ddb-$name-windows-latest.zip" ]; then
        echo "Not found: $dir/ddb-$name-windows-latest.zip" >&2
        echo "Download the artifact of that name of https://github.com/DeaDBeeF-Player/ddb-windows-deps (the workflows" >&2
        echo "do it into windows-deps-dl/), or set WINDOWS_DEPS_DIR to the folder which has it." >&2
        exit 1
    fi
done

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$WINDOWS_CROSS_SYSROOT"

for name in ffmpeg curl; do
    zip="$dir/ddb-$name-windows-latest.zip"
    unzip -q "$zip" -d "$tmp"
    root="$(ls -d "$tmp/$name"-*-windows-x86_64 2> /dev/null | head -1)"
    if [ -z "$root" ] || [ ! -d "$root/include" ] || [ ! -d "$root/lib" ] || [ ! -d "$root/bin" ]; then
        echo "unexpected layout of $zip: no include, lib and bin folders" >&2
        exit 1
    fi

    # The sysroot has the prefix of the MSYS2 packages, /ucrt64, and Meson adds the sysroot folder to the paths of the
    # .pc files (meson/machines/windows-x86_64.ini). The .pc files of the zips are relocatable
    # (prefix=${pcfiledir}/../..), which would make an absolute path with the sysroot added once more.
    for pc in "$root"/lib/pkgconfig/*.pc; do
        sed -i.bak 's|^prefix=.*|prefix=/ucrt64|' "$pc"
        rm -f "$pc.bak"
    done

    cp -R "$root/include" "$root/lib" "$root/bin" "$WINDOWS_CROSS_SYSROOT/"
    echo "Installed $(basename "$root") into $WINDOWS_CROSS_SYSROOT"
done
