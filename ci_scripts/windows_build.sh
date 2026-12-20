#!/bin/bash
# Builds the Windows folders bin/release and bin/debug (with a console) with Meson, from the root of the source folder.
# Expects the environment of ci_scripts/windows_cross_env.sh, which the caller has sourced.
#
#   ci_scripts/windows_build.sh [release|debug]...    (default: both)
#
# The CocoaUI plugin is built too; the GTK UI stays the default.
# DDB_MESON_ARGS: additional options of "meson setup" (for a new build folder), e.g. -Dcocoaui_windows=disabled
set -e

if [ $# = 0 ]; then
    set -- release debug
fi

for config in "$@"; do
    build="build/windows-$config"
    if [ "$config" = debug ]; then
        args="--buildtype=debug"
        strip=""
    else
        args="--buildtype=debugoptimized -Ddebug=false"
        strip="--strip"
    fi
    if [ ! -f "$build/build.ninja" ]; then
        meson setup "$build" --cross-file "$WINDOWS_CROSS_DIR/sysroot.ini" \
            --cross-file meson/machines/windows-x86_64.ini --prefix=/deadbeef $args -Dcocoaui_windows=enabled \
            $DDB_MESON_ARGS
    fi
    ninja -C "$build"

    # meson install into a staging folder, which windows_postbuild.sh completes
    rm -rf "$build/stage" "bin/$config"
    DESTDIR="$PWD/$build/stage" meson install -C "$build" --no-rebuild $strip > "$build/install.log"
    mkdir -p bin
    mv "$build/stage/deadbeef" "bin/$config"
    scripts/windows_postbuild.sh "bin/$config" > "$build/postbuild.log"
done
