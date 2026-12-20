#!/bin/bash
# Environment for cross-compiling the Windows build on a Linux or macOS host.
# Meant to be sourced, after the toolchain and sysroot have been installed
# into $WINDOWS_CROSS_DIR (see the "windows" case in ci_scripts/build.sh).

WINDOWS_CROSS_DIR="${WINDOWS_CROSS_DIR:-$PWD/windows-cross}"
export WINDOWS_CROSS_DIR

# llvm-mingw: clang toolchain targeting x86_64-w64-mingw32 (UCRT)
LLVM_MINGW="$WINDOWS_CROSS_DIR/llvm-mingw"
# MSYS2 ucrt64 packages extracted by ci_scripts/msys2_sysroot.py
export WINDOWS_CROSS_SYSROOT="$WINDOWS_CROSS_DIR/sysroot/ucrt64"
# directory with runtime DLLs of the toolchain (libc++.dll, libunwind.dll, ...)
export WINDOWS_CROSS_RUNTIME_BIN="$LLVM_MINGW/x86_64-w64-mingw32/bin"

export PATH="$LLVM_MINGW/bin:$PATH"
# Meson of scripts/setup_windows_cross.sh, on hosts which have none
if [ -d "$WINDOWS_CROSS_DIR/venv/bin" ]; then
    export PATH="$PATH:$WINDOWS_CROSS_DIR/venv/bin"
fi

# The compilers, flags and pkg-config folders are in meson/machines/windows-x86_64.ini, which needs this file first.
# No CC, CFLAGS etc. here: Meson would take them for the tools of the build machine.
printf "[constants]\nsysroot = '%s'\n" "$WINDOWS_CROSS_DIR/sysroot" > "$WINDOWS_CROSS_DIR/sysroot.ini"
unset PKG_CONFIG_PATH
