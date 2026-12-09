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

# premake5.lua uses "windres" as is, and llvm-windres needs to be invoked using its full name to find its sysroot
mkdir -p "$WINDOWS_CROSS_DIR/shim"
cat > "$WINDOWS_CROSS_DIR/shim/windres" <<EOF
#!/bin/sh
exec "$LLVM_MINGW/bin/x86_64-w64-mingw32-windres" "\$@"
EOF
chmod +x "$WINDOWS_CROSS_DIR/shim/windres"

export PATH="$WINDOWS_CROSS_DIR/shim:$LLVM_MINGW/bin:$PATH"

# premake5.lua uses this to find headers
export MSYSTEM_PREFIX="$WINDOWS_CROSS_SYSROOT"

# pkg-config files have prefix=/ucrt64, and need to be relocated
export PKG_CONFIG_SYSROOT_DIR="$WINDOWS_CROSS_DIR/sysroot"
export PKG_CONFIG_LIBDIR="$WINDOWS_CROSS_SYSROOT/lib/pkgconfig:$WINDOWS_CROSS_SYSROOT/share/pkgconfig"
unset PKG_CONFIG_PATH

export CC=x86_64-w64-mingw32-clang
export CXX=x86_64-w64-mingw32-clang++
export AR=x86_64-w64-mingw32-ar
export RANLIB=x86_64-w64-mingw32-ranlib
# -idirafter, so that the toolchain's own headers take precedence
export CFLAGS="-idirafter $WINDOWS_CROSS_SYSROOT/include"
export CXXFLAGS="-idirafter $WINDOWS_CROSS_SYSROOT/include"
export LDFLAGS="-L$WINDOWS_CROSS_SYSROOT/lib"
