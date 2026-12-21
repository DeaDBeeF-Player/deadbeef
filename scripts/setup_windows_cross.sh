#!/usr/bin/env bash
#
#    DeaDBeeF -- the music player
#    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors
#
#    This software is provided 'as-is', without any express or implied
#    warranty.  In no event will the authors be held liable for any damages
#    arising from the use of this software.
#
#    Permission is granted to anyone to use this software for any purpose,
#    including commercial applications, and to alter it and redistribute it
#    freely, subject to the following restrictions:
#
#    1. The origin of this software must not be misrepresented; you must not
#     claim that you wrote the original software. If you use this software
#     in a product, an acknowledgment in the product documentation would be
#     appreciated but is not required.
#
#    2. Altered source versions must be plainly marked as such, and must not be
#     misrepresented as being the original software.
#
#    3. This notice may not be removed or altered from any source distribution.
#
# Installs what cross-compiling the Windows build on macOS (or Linux) needs into windows-cross/ (or $WINDOWS_CROSS_DIR):
# the llvm-mingw toolchain, the MSYS2 ucrt64 packages of the libraries, and Meson if the system has none. Nothing is
# installed outside of that folder. ninja, pkg-config, nasm, msgfmt, glib-compile-resources and glib-compile-schemas
# are taken from the system (Homebrew: ninja pkgconf nasm gettext glib).
#
#   scripts/setup_windows_cross.sh
#
# A folder which already has a part keeps it.
set -euo pipefail

LLVM_MINGW_VERSION="20261202"
# gtk3 and gtk2 are only for builds with the GTK UI (-Dgtk3=enabled), which the Windows package doesn't ship
PACKAGES=(libzip dlfcn jansson libiconv mpg123 flac curl portaudio faad2 wavpack libvorbis libogg
    opusfile opus libsndfile libsamplerate libdispatch libblocksruntime-swift openssl gtk3 gtk2)

repo="$(cd "$(dirname "$0")/.." && pwd)"
dir="${WINDOWS_CROSS_DIR:-$repo/windows-cross}"

missing=""
for tool in ninja pkg-config nasm msgfmt glib-compile-resources glib-compile-schemas python3; do
    command -v "$tool" > /dev/null || missing="$missing $tool"
done
if [ -n "$missing" ]; then
    echo "missing tools:$missing" >&2
    exit 1
fi

mkdir -p "$dir"

if [ ! -x "$dir/llvm-mingw/bin/x86_64-w64-mingw32-clang" ]; then
    # the same toolchain which ApeKitten's own Windows build uses
    apekitten="$repo/external/ApeKitten/windows-cross/llvm-mingw"
    if [ -x "$apekitten/bin/x86_64-w64-mingw32-clang" ]; then
        ln -sfn "$apekitten" "$dir/llvm-mingw"
    else
        case "$(uname -s)-$(uname -m)" in
            Darwin-*) host="macos-universal" ;;
            Linux-x86_64) host="ubuntu-22.04-x86_64" ;;
            Linux-aarch64) host="ubuntu-22.04-aarch64" ;;
            *) echo "no llvm-mingw build for this host" >&2; exit 1 ;;
        esac
        name="llvm-mingw-$LLVM_MINGW_VERSION-ucrt-$host"
        curl -fL -o "$dir/llvm-mingw.tar.xz" \
            "https://github.com/mstorsjo/llvm-mingw/releases/download/$LLVM_MINGW_VERSION/$name.tar.xz"
        mkdir -p "$dir/llvm-mingw"
        tar -xf "$dir/llvm-mingw.tar.xz" -C "$dir/llvm-mingw" --strip-components=1
    fi
fi

# (written when all packages are extracted)
if [ ! -f "$dir/sysroot/packages.txt" ]; then
    python3 -I "$repo/ci_scripts/msys2_sysroot.py" "$dir/pkgcache" "$dir/sysroot" "${PACKAGES[@]}"
fi

# FFmpeg is not an MSYS2 package, see ci_scripts/windows_ffmpeg.sh: a prebuilt zip, which is optional here
# (WINDOWS_FFMPEG_ZIP, or ffmpeg-dl/ of the source folder); the Windows build needs it
if [ ! -f "$dir/sysroot/ucrt64/bin/avcodec-63.dll" ]; then
    if (cd "$repo" && WINDOWS_CROSS_SYSROOT="$dir/sysroot/ucrt64" ci_scripts/windows_ffmpeg.sh); then
        :
    else
        echo "NOTE: FFmpeg is not installed yet, see above. Run ci_scripts/windows_ffmpeg.sh later" >&2
        echo "(with WINDOWS_CROSS_SYSROOT=$dir/sysroot/ucrt64) before building." >&2
    fi
fi

if [ ! -x "$dir/venv/bin/meson" ] && ! command -v meson > /dev/null; then
    python3 -m venv "$dir/venv"
    "$dir/venv/bin/pip" install --quiet meson
fi

echo "Windows cross tools are in $dir"
