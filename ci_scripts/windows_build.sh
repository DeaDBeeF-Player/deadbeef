#!/bin/bash
# Builds the Windows folders bin/release and bin/debug (with a console) with Meson, from the root of the source folder.
# Expects the environment of ci_scripts/windows_cross_env.sh, which the caller has sourced.
#
#   ci_scripts/windows_build.sh [release|debug]...    (default: both)
#
# The CocoaUI plugin (cocoaui_windows) is the default UI, and the GTK UI is not built: no gtkui, and none of the plugins
# which need it (lyrics, pltbrowser, shellexecui, converter_gtk3). To build with GTK, pass -Dgtk3=enabled in
# DDB_MESON_ARGS.
# DDB_MESON_ARGS: additional Meson options, e.g. -Dcocoaui_windows=disabled. They come after the options of this script,
# and are applied to an existing build folder too (with "meson configure"; options of "meson setup" other than -D are
# only used for a new folder).
set -e

# No localization (-Dnls=false): CocoaUI has none, so the package has no gettext (libintl) and no locale folder
options="-Dcocoaui_windows=enabled -Dgtk2=disabled -Dgtk3=disabled -Dnls=false"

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
            --cross-file meson/machines/windows-x86_64.ini --prefix=/deadbeef $args $options $DDB_MESON_ARGS
    else
        meson configure "$build" $options $DDB_MESON_ARGS
    fi
    ninja -C "$build"

    # meson install into a staging folder, which windows_postbuild.sh completes
    rm -rf "$build/stage" "bin/$config"
    DESTDIR="$PWD/$build/stage" meson install -C "$build" --no-rebuild $strip > "$build/install.log"
    mkdir -p bin
    mv "$build/stage/deadbeef" "bin/$config"
    scripts/windows_postbuild.sh "bin/$config" > "$build/postbuild.log"
done
