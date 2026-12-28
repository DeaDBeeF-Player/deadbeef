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

# -Dnls=true is the default, but build folders made by an older version of this script have it switched off
options="-Dcocoaui_windows=enabled -Dgtk2=disabled -Dgtk3=disabled -Dnls=true"

if [ $# = 0 ]; then
    set -- release debug
fi

# Selectors of different modules are different pointers (plugin and libapekitten.dll): "== @selector(x)" never matches,
# sel_isEqual is required. Fails the build when plugins/cocoaui has such a comparison (a line which is fine gets the
# comment "// check-selector-compare: ok"). Unless the plugin is not built.
case " $options $DDB_MESON_ARGS " in
*" -Dcocoaui_windows=disabled "*) ;;
*) external/ApeKitten/scripts/check-selector-compare.sh plugins/cocoaui ;;
esac

for config in "$@"; do
    build="build/windows-$config"
    if [ "$config" = debug ]; then
        args="--buildtype=debug"
        ndebug="-Db_ndebug=false"
        strip=""
    else
        args="--buildtype=debugoptimized -Ddebug=false"
        # (existing build folders get it too)
        ndebug="-Db_ndebug=true"
        strip="--strip"
    fi
    if [ ! -f "$build/build.ninja" ]; then
        meson setup "$build" --cross-file "$WINDOWS_CROSS_DIR/sysroot.ini" \
            --cross-file meson/machines/windows-x86_64.ini --prefix=/deadbeef $args $ndebug $options $DDB_MESON_ARGS
    else
        meson configure "$build" $ndebug $options $DDB_MESON_ARGS
    fi
    ninja -C "$build"
    if [ "$config" != debug ]; then
        python3 scripts/check_release_flags.py "$build"
    fi

    # meson install into a staging folder, which windows_postbuild.sh completes
    rm -rf "$build/stage" "bin/$config"
    DESTDIR="$PWD/$build/stage" meson install -C "$build" --no-rebuild $strip > "$build/install.log"
    mkdir -p bin
    mv "$build/stage/deadbeef" "bin/$config"
    scripts/windows_postbuild.sh "bin/$config" > "$build/postbuild.log"
done
