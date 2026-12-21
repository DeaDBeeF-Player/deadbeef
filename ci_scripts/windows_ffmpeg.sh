#!/bin/bash
# Installs FFmpeg for Windows into the sysroot of the Windows cross build: headers, import libraries and pkg-config files
# (include/, lib/) and the DLLs (bin/), which scripts/windows_postbuild.sh copies into the package.
#
# FFmpeg is a prebuilt, minimal audio-only build: the zip of the artifact "ddb-ffmpeg-windows-latest.zip" of the
# ddb-ffmpeg-windows-build repository (https://github.com/DeaDBeeF-Player/ddb-ffmpeg-windows-build), which the GitHub
# workflows download into ffmpeg-dl/ (dawidd6/action-download-artifact). It replaces the MSYS2 ffmpeg package, which
# pulls in about 80 DLLs (librsvg, cairo, pango, x264, ...).
#
#   ci_scripts/windows_ffmpeg.sh [ddb-ffmpeg-windows-latest.zip]
#
# Without an argument: $WINDOWS_FFMPEG_ZIP, or ffmpeg-dl/ddb-ffmpeg-windows-latest.zip. The file has the name of the
# artifact, and it is the zip built by the ddb-ffmpeg-windows-build repository (which unpacks to the folder
# ffmpeg-<version>-windows-x86_64/), not the artifact container of GitHub: extract that first if it was not extracted
# by the download.
# Expects the environment of ci_scripts/windows_cross_env.sh (WINDOWS_CROSS_SYSROOT).
set -e

if [ -z "$WINDOWS_CROSS_SYSROOT" ]; then
    echo "WINDOWS_CROSS_SYSROOT must be set, see ci_scripts/windows_cross_env.sh" >&2
    exit 1
fi

zip="${1:-$WINDOWS_FFMPEG_ZIP}"
if [ -z "$zip" ]; then
    zip="ffmpeg-dl/ddb-ffmpeg-windows-latest.zip"
fi
if [ ! -f "$zip" ]; then
    echo "FFmpeg for Windows not found: $zip" >&2
    echo "Download the artifact ddb-ffmpeg-windows-latest.zip of the ddb-ffmpeg-windows-build repository" >&2
    echo "(the workflows do it into ffmpeg-dl/), or set WINDOWS_FFMPEG_ZIP to the path of the zip." >&2
    exit 1
fi

tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT

unzip -q "$zip" -d "$tmp"
root="$(ls -d "$tmp"/ffmpeg-*-windows-x86_64 2> /dev/null | head -1)"
if [ -z "$root" ] || [ ! -d "$root/include" ] || [ ! -d "$root/lib" ] || [ ! -d "$root/bin" ]; then
    echo "unexpected layout of $zip: no include, lib and bin folders" >&2
    exit 1
fi

mkdir -p "$WINDOWS_CROSS_SYSROOT"
cp -R "$root/include" "$root/lib" "$root/bin" "$WINDOWS_CROSS_SYSROOT/"

# The sysroot has the prefix of the MSYS2 packages, /ucrt64, and Meson adds the sysroot folder to the paths of the .pc
# files (meson/machines/windows-x86_64.ini). The .pc files of the zip are relocatable (prefix=${pcfiledir}/../..),
# which would make an absolute path with the sysroot added once more.
for pc in "$WINDOWS_CROSS_SYSROOT"/lib/pkgconfig/libav*.pc; do
    sed -i.bak 's|^prefix=.*|prefix=/ucrt64|' "$pc"
    rm -f "$pc.bak"
done

echo "Installed $(basename "$zip") into $WINDOWS_CROSS_SYSROOT"
