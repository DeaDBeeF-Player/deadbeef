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
# What the Windows build is cross-compiled with, in one place for the CI (the "windows" case of ci_scripts/build.sh)
# and for a build by hand (scripts/setup_windows_cross.sh): the llvm-mingw release and the MSYS2 ucrt64 packages of
# the libraries. Sourced by both (bash). FFmpeg and curl are not among them, see ci_scripts/windows_deps.sh.

LLVM_MINGW_VERSION="20261202"
WINDOWS_MSYS2_PACKAGES=(libzip dlfcn jansson libiconv mpg123 flac portaudio faad2 wavpack libvorbis libogg
    opusfile opus libsndfile libsamplerate libdispatch libblocksruntime-swift)
# Only for builds with the GTK UI (-Dgtk3=enabled), which the Windows package doesn't ship: installed by
# scripts/setup_windows_cross.sh, not by the CI
WINDOWS_MSYS2_GTK_PACKAGES=(gtk3 gtk2)
