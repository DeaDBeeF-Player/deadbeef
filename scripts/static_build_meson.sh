#!/bin/bash
# The static release build: configures, builds and installs into static/<arch>/deadbeef-<version>.
#
#   [ARCH=x86_64] scripts/static_build_meson.sh [--debug] [meson setup options...]
#
# The build settings are in the machine files of meson/machines/. The script does what those can't:
# - makes a copy of static-deps without the files which must not be linked, and a copy of external/apbuild, which is
#   generated into: nothing in these folders of the source tree is changed
# - picks the machine files for ARCH (default: the host's)
# - enables CocoaUI when static-deps has GTK 3.24
#
# The build folder is build/static-<arch> (or $BUILD_DIR), it is made anew on every run.
# Unit tests of it: meson test -C build/static-<arch> --print-errorlogs

set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
HOST_ARCH=$(uname -m)
ARCH=${ARCH:-$HOST_ARCH}
BUILDTYPE=release
MESON_ARGS=()
for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        BUILDTYPE=debug
    else
        MESON_ARGS+=("$arg")
    fi
done

FILE_OPTION=--native-file
CROSS=false
case "$ARCH" in
    aarch64)
        STATIC_DEPS="$ROOT/static-deps/lib-aarch64"
        ;;
    x86_64)
        STATIC_DEPS="$ROOT/static-deps/lib-x86-64"
        if [[ "$HOST_ARCH" != "$ARCH" ]]; then
            FILE_OPTION=--cross-file
            CROSS=true
        fi
        ;;
    *)
        echo "Unsupported arch: $ARCH"
        exit 1
        ;;
esac
if ! $CROSS && [[ "$HOST_ARCH" != "$ARCH" ]]; then
    echo "Can't build for $ARCH on $HOST_ARCH"
    exit 1
fi
if [ ! -d "$STATIC_DEPS" ]; then
    echo "No $STATIC_DEPS"
    exit 1
fi

# The build folder
BUILD=${BUILD_DIR:-$ROOT/build/static-$ARCH}
mkdir -p "$BUILD"
BUILD=$(cd "$BUILD" && pwd)
if [ -n "$(ls -A "$BUILD")" ]; then
    # only remove a folder of an earlier run of this script
    if [ ! -f "$BUILD/paths.ini" ]; then
        echo "$BUILD is not empty, and was not made by this script"
        exit 1
    fi
    rm -rf "$BUILD"
    mkdir -p "$BUILD"
fi
cat > "$BUILD/paths.ini" <<EOF
[constants]
ddb_static_deps = '$BUILD/static-deps'
apbuild = '$BUILD/apbuild'
EOF

# static-deps: without the libstdc++ (older than the toolchain's) and the shared libraries which have to be linked
# statically
cp -a "$STATIC_DEPS" "$BUILD/static-deps"
rm -f "$BUILD"/static-deps/lib/libstdc* "$BUILD"/static-deps/lib/*-linux-gnu/libstdc*
for name in libcddb sndfile faad libz libzip libav libopus dbus expat libmad libmpg123 wavpack samplerate; do
    find "$BUILD/static-deps/lib" ! -type d -name "*$name*so*" -delete
done

# apbuild: apsymbols.h is made from the libc of the host, or taken as committed for a cross build
cp -a "$ROOT/external/apbuild" "$BUILD/apbuild"
if [[ "$ARCH" == "aarch64" ]]; then
    rm -f "$BUILD/apbuild/ctype.h"
fi
(
    cd "$BUILD/apbuild"
    if ! $CROSS; then
        BUILDLIST_ARCH=$ARCH ./buildlist.py
    fi
    ARCH=$ARCH ./apinit
)

# CocoaUI needs GTK >= 3.24 (static-deps has 3.10.8 for gtkui). A CI build must not lose the plugin silently.
if [ -d "$BUILD/static-deps/gtk-3.24" ]; then
    echo "CocoaUI: using GTK 3.24 from $STATIC_DEPS/gtk-3.24"
    COCOAUI=enabled
else
    if [ -n "$CI" ] && [[ " ${MESON_ARGS[*]} " != *" -Dcocoaui_gtk3=disabled "* ]]; then
        echo "CocoaUI: no $STATIC_DEPS/gtk-3.24 (to build without the plugin: -Dcocoaui_gtk3=disabled)"
        exit 1
    fi
    echo "CocoaUI: no $STATIC_DEPS/gtk-3.24, CocoaUI is NOT built"
    COCOAUI=disabled
fi

MACHINE="$ROOT/meson/machines"
FILES=($FILE_OPTION "$BUILD/paths.ini" $FILE_OPTION "$MACHINE/static-$ARCH.ini" $FILE_OPTION "$MACHINE/static.ini")
if $CROSS; then
    FILES+=($FILE_OPTION "$MACHINE/static-$ARCH-cross.ini")
fi

meson setup "$BUILD" "$ROOT" "${FILES[@]}" --buildtype=$BUILDTYPE -Dcocoaui_gtk3=$COCOAUI "${MESON_ARGS[@]}"
meson compile -C "$BUILD"
if [[ "$BUILDTYPE" == "release" ]]; then
    python3 "$ROOT/scripts/check_release_flags.py" "$BUILD"
fi

. "$ROOT/build_data/VERSION"
meson install -C "$BUILD" --no-rebuild --destdir "$ROOT/static/$ARCH/deadbeef-$DDB_VERSION"
