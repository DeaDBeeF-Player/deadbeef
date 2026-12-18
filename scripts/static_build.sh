#!/bin/bash

DEBUG=false

for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        DEBUG=true
        break
    fi
done

. build_data/VERSION
VERSION=$DDB_VERSION
ORIGIN=$PWD
STATIC_DEPS="$ORIGIN/static-deps"
AP=$ORIGIN/external/apbuild
if [[ "$ARCH" == "i686" ]]; then
    STATIC_DEPS="$STATIC_DEPS/lib-x86-32"
    export CFLAGS="-m32 -I$STATIC_DEPS/include"
    export LDFLAGS="-m32 -L$STATIC_DEPS/lib -L$STATIC_DEPS/lib/i386-linux-gnu"
    export CONFIGURE_FLAGS="--build=i686-unknown-linux-gnu"
    export LIBRARY_PATH="$STATIC_DEPS/lib"
    export PKG_CONFIG_PATH="$STATIC_DEPS/lib/pkgconfig"
    export GTK_ROOT_310="$STATIC_DEPS/gtk-3.10.8";
    export GTK_ROOT_216="$STATIC_DEPS/gtk-2.16.0";

    export GTK2_216_CFLAGS="-I${GTK_ROOT_216}/include/gtk-2.0 -I${GTK_ROOT_216}/lib/gtk-2.0/include -I${GTK_ROOT_216}/include/atk-1.0 -I${GTK_ROOT_216}/include/cairo -I${GTK_ROOT_216}/include/pango-1.0 -I${GTK_ROOT_216}/include -I${GTK_ROOT_216}/include/glib-2.0 -I${GTK_ROOT_216}/lib/glib-2.0/include"
    export GTK2_216_LIBS="-L${GTK_ROOT_216}/lib -lgtk-x11-2.0 -lpango-1.0 -lcairo -lgdk-x11-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

    export GTK3_310_CFLAGS="-I${GTK_ROOT_310}/include/gtk-3.0 -I${GTK_ROOT_310}/include/at-spi2-atk/2.0 -I${GTK_ROOT_310}/include/at-spi-2.0 -I${GTK_ROOT_310}/include/dbus-1.0 -I${GTK_ROOT_310}/lib/i386-linux-gnu/dbus-1.0/include -I${GTK_ROOT_310}/include/gtk-3.0 -I${GTK_ROOT_310}/include/gio-unix-2.0/ -I${GTK_ROOT_310}/include/mirclient -I${GTK_ROOT_310}/include/mircore -I${GTK_ROOT_310}/include/mircookie -I${GTK_ROOT_310}/include/cairo -I${GTK_ROOT_310}/include/pango-1.0 -I${GTK_ROOT_310}/include/harfbuzz -I${GTK_ROOT_310}/include/pango-1.0 -I${GTK_ROOT_310}/include/atk-1.0 -I${GTK_ROOT_310}/include/cairo -I${GTK_ROOT_310}/include/pixman-1 -I${GTK_ROOT_310}/include/freetype2 -I${GTK_ROOT_310}/include/libpng12 -I${GTK_ROOT_310}/include/gdk-pixbuf-2.0 -I${GTK_ROOT_310}/include/libpng12 -I${GTK_ROOT_310}/include/glib-2.0 -I${GTK_ROOT_310}/lib/glib-2.0/include"
    export GTK3_310_LIBS="-L${GTK_ROOT_310}/lib -L${GTK_ROOT_310}/lib -L${GTK_ROOT_310}/lib/i386-linux-gnu -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -latk-1.0 -lcairo-gobject -lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

elif [[ "$ARCH" == "x86_64" ]]; then
    STATIC_DEPS="$STATIC_DEPS/lib-x86-64"
    export CFLAGS="-m64 -I$STATIC_DEPS/include"
    export LDFLAGS="-m64 -L$STATIC_DEPS/lib -L$STATIC_DEPS/lib/x86_64-linux-gnu"
    HOST_ARCH="$(uname -m)"
    if [[ "$HOST_ARCH" != "x86_64" ]]; then
        export CONFIGURE_FLAGS="--build=${HOST_ARCH}-unknown-linux-gnu --host=x86_64-linux-gnu"
        export APBUILD_CC="x86_64-linux-gnu-clang"
        export STRIP="x86_64-linux-gnu-strip"
    else
        export CONFIGURE_FLAGS="--build=x86_64-unknown-linux-gnu"
    fi
# Keeping this here for debugging (faster builds)
#    export CONFIGURE_FLAGS="--build=x86_64-unknown-linux-gnu --disable-gtk2 --disable-gtk3 --disable-gme --disable-sid --disable-dumb --disable-psf --disable-nls --disable-adplug --disable-converter --disable-aac --disable-pltbrowser --disable-soundtouch --disable-mp3 --disable-oss --disable-alsa --disable-oss --disable-pipewire --disable-vtx --disable-sc68 --disable-musepack --disable-tta --disable-dca --disable-mms --disable-m3u --disable-shn --disable-mono2stereo --disable-wildmidi --disable-shellexec --disable-notify --disable-pulse --disable-supereq --disable-ffap"
    export LIBRARY_PATH="$STATIC_DEPS/lib"
    export PKG_CONFIG_PATH="$STATIC_DEPS/lib/pkgconfig"
    export GTK_ROOT_310="$STATIC_DEPS/gtk-3.10.8";
    export GTK_ROOT_216="$STATIC_DEPS/gtk-2.16.0";

    export GTK2_216_CFLAGS="-I${GTK_ROOT_216}/include/gtk-2.0 -I${GTK_ROOT_216}/lib/gtk-2.0/include -I${GTK_ROOT_216}/include/atk-1.0 -I${GTK_ROOT_216}/include/cairo -I${GTK_ROOT_216}/include/pango-1.0 -I${GTK_ROOT_216}/include -I${GTK_ROOT_216}/include/glib-2.0 -I${GTK_ROOT_216}/lib/glib-2.0/include"
    export GTK2_216_LIBS="-L${GTK_ROOT_216}/lib -lgtk-x11-2.0 -lpango-1.0 -lcairo -lgdk-x11-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

    export GDK_PIXBUF_LIBS="-L${GTK_ROOT_216}/lib -lgdk_pixbuf-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

    export GTK3_310_CFLAGS="-I${GTK_ROOT_310}/include/at-spi-2.0 -I${GTK_ROOT_310}/include/at-spi2-atk/2.0 -I${GTK_ROOT_310}/include/atk-1.0 -I${GTK_ROOT_310}/include/cairo -I${GTK_ROOT_310}/include/dbus-1.0 -I${GTK_ROOT_310}/include/freetype2 -I${GTK_ROOT_310}/include/gdk-pixbuf-2.0 -I${GTK_ROOT_310}/include/gio-unix-2.0/ -I${GTK_ROOT_310}/include/glib-2.0 -I${GTK_ROOT_310}/include/gtk-3.0 -I${GTK_ROOT_310}/include/gtk-3.0 -I${GTK_ROOT_310}/include/harfbuzz -I${GTK_ROOT_310}/include/libpng12 -I${GTK_ROOT_310}/include/mirclient -I${GTK_ROOT_310}/include/mircookie -I${GTK_ROOT_310}/include/mircore -I${GTK_ROOT_310}/include/pango-1.0 -I${GTK_ROOT_310}/include/pixman-1 -I${GTK_ROOT_310}/lib/dbus-1.0/include -I${GTK_ROOT_310}/lib/glib-2.0/include"
    export GTK3_310_LIBS="-L${GTK_ROOT_310}/lib -L${GTK_ROOT_310}/lib/x86_64-linux-gnu -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -latk-1.0 -lcairo-gobject -lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

    # GTK 3.24 for the CocoaUI plugin. The directory is a placeholder: the static-deps update has to provide it.
    GTK_ROOT_324="$STATIC_DEPS/gtk-3.24"
    GTK3_324_CFLAGS="-I${GTK_ROOT_324}/include/at-spi-2.0 -I${GTK_ROOT_324}/include/at-spi2-atk/2.0 -I${GTK_ROOT_324}/include/atk-1.0 -I${GTK_ROOT_324}/include/cairo -I${GTK_ROOT_324}/include/dbus-1.0 -I${GTK_ROOT_324}/include/freetype2 -I${GTK_ROOT_324}/include/gdk-pixbuf-2.0 -I${GTK_ROOT_324}/include/gio-unix-2.0/ -I${GTK_ROOT_324}/include/glib-2.0 -I${GTK_ROOT_324}/include/gtk-3.0 -I${GTK_ROOT_324}/include/harfbuzz -I${GTK_ROOT_324}/include/libpng16 -I${GTK_ROOT_324}/include/pango-1.0 -I${GTK_ROOT_324}/include/pixman-1 -I${GTK_ROOT_324}/lib/dbus-1.0/include -I${GTK_ROOT_324}/lib/glib-2.0/include"
    GTK3_324_LIBS="-L${GTK_ROOT_324}/lib -L${GTK_ROOT_324}/lib/x86_64-linux-gnu -Wl,-rpath-link,${GTK_ROOT_324}/lib -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -latk-1.0 -lcairo-gobject -lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

# using clang requires higher version of libstdc++, than provided in staticdeps, so remove it
    rm -f $STATIC_DEPS/lib/libstdc*
elif [[ "$ARCH" == "aarch64" ]]; then
    STATIC_DEPS="$STATIC_DEPS/lib-aarch64"
    export CFLAGS="-I$STATIC_DEPS/include -fno-builtin"
    export LDFLAGS="-L$STATIC_DEPS/lib -L$STATIC_DEPS/lib/aarch64-linux-gnu"
    export CONFIGURE_FLAGS="--build=aarch64-unknown-linux-gnu"
# Keeping this here for debugging (faster builds)
#    export CONFIGURE_FLAGS="--build=aarch64-unknown-linux-gnu --disable-gtk2 --disable-gtk3 --disable-gme --disable-sid --disable-dumb --disable-psf --disable-nls --disable-adplug --disable-converter --disable-aac --disable-pltbrowser --disable-soundtouch --disable-mp3 --disable-oss --disable-alsa --disable-oss --disable-pipewire --disable-vtx --disable-sc68 --disable-musepack --disable-tta --disable-dca --disable-mms --disable-m3u --disable-shn --disable-mono2stereo --disable-wildmidi --disable-shellexec --disable-notify --disable-pulse --disable-supereq --disable-ffap"
    export LIBRARY_PATH="$STATIC_DEPS/lib"
    export PKG_CONFIG_PATH="$STATIC_DEPS/lib/pkgconfig"
    export GTK_ROOT_310="$STATIC_DEPS/gtk-3.10.8";
    export GTK_ROOT_216=$GTK_ROOT_310;

    export GDK_PIXBUF_LIBS="-L${GTK_ROOT_310}/lib -L${GTK_ROOT_310}/lib/aarch64-linux-gnu -lgdk_pixbuf-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

    export GTK3_310_CFLAGS="-I${GTK_ROOT_310}/include/at-spi-2.0 -I${GTK_ROOT_310}/include/at-spi2-atk/2.0 -I${GTK_ROOT_310}/include/atk-1.0 -I${GTK_ROOT_310}/include/cairo -I${GTK_ROOT_310}/include/dbus-1.0 -I${GTK_ROOT_310}/include/freetype2 -I${GTK_ROOT_310}/include/gdk-pixbuf-2.0 -I${GTK_ROOT_310}/include/gio-unix-2.0/ -I${GTK_ROOT_310}/include/glib-2.0 -I${GTK_ROOT_310}/include/gtk-3.0 -I${GTK_ROOT_310}/include/harfbuzz -I${GTK_ROOT_310}/include/libpng12 -I${GTK_ROOT_310}/include/mirclient -I${GTK_ROOT_310}/include/mircookie -I${GTK_ROOT_310}/include/mircore -I${GTK_ROOT_310}/include/pango-1.0 -I${GTK_ROOT_310}/include/pixman-1 -I${GTK_ROOT_310}/lib/aarch64-linux-gnu/glib-2.0/include -I${GTK_ROOT_310}/lib/dbus-1.0/include"
    export GTK3_310_LIBS="-L${GTK_ROOT_310}/lib -L${GTK_ROOT_310}/lib/aarch64-linux-gnu -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -latk-1.0 -lcairo-gobject -lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

    # GTK 3.24 for the CocoaUI plugin. The directory is a placeholder: the static-deps update has to provide it.
    GTK_ROOT_324="$STATIC_DEPS/gtk-3.24"
    GTK3_324_CFLAGS="-I${GTK_ROOT_324}/include/at-spi-2.0 -I${GTK_ROOT_324}/include/at-spi2-atk/2.0 -I${GTK_ROOT_324}/include/atk-1.0 -I${GTK_ROOT_324}/include/cairo -I${GTK_ROOT_324}/include/dbus-1.0 -I${GTK_ROOT_324}/include/freetype2 -I${GTK_ROOT_324}/include/gdk-pixbuf-2.0 -I${GTK_ROOT_324}/include/gio-unix-2.0/ -I${GTK_ROOT_324}/include/glib-2.0 -I${GTK_ROOT_324}/include/gtk-3.0 -I${GTK_ROOT_324}/include/harfbuzz -I${GTK_ROOT_324}/include/libpng16 -I${GTK_ROOT_324}/include/pango-1.0 -I${GTK_ROOT_324}/include/pixman-1 -I${GTK_ROOT_324}/lib/glib-2.0/include -I${GTK_ROOT_324}/lib/dbus-1.0/include"
    GTK3_324_LIBS="-L${GTK_ROOT_324}/lib -L${GTK_ROOT_324}/lib/aarch64-linux-gnu -Wl,-rpath-link,${GTK_ROOT_324}/lib -lgtk-3 -lgdk-3 -lpangocairo-1.0 -lpango-1.0 -latk-1.0 -lcairo-gobject -lcairo -lgdk_pixbuf-2.0 -lgio-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

    export GTK2_216_CFLAGS="-I${GTK_ROOT_310}/include/at-spi-2.0 -I${GTK_ROOT_310}/include/at-spi2-atk/2.0 -I${GTK_ROOT_310}/include/atk-1.0 -I${GTK_ROOT_310}/include/cairo -I${GTK_ROOT_310}/include/dbus-1.0 -I${GTK_ROOT_310}/include/freetype2 -I${GTK_ROOT_310}/include/gdk-pixbuf-2.0 -I${GTK_ROOT_310}/include/gio-unix-2.0/ -I${GTK_ROOT_310}/include/glib-2.0 -I${GTK_ROOT_310}/include/gtk-2.0 -I${GTK_ROOT_310}/include/harfbuzz -I${GTK_ROOT_310}/include/libpng12 -I${GTK_ROOT_310}/include/mirclient -I${GTK_ROOT_310}/include/mircookie -I${GTK_ROOT_310}/include/mircore -I${GTK_ROOT_310}/include/pango-1.0 -I${GTK_ROOT_310}/include/pixman-1 -I${GTK_ROOT_310}/lib/aarch64-linux-gnu/glib-2.0/include -I${GTK_ROOT_310}/lib/aarch64-linux-gnu/gtk-2.0/include -I${GTK_ROOT_310}/lib/dbus-1.0/include"
    export GTK2_216_LIBS="-L${GTK_ROOT_216}/lib -L${GTK_ROOT_216}/lib/aarch64-linux-gnu -lgtk-x11-2.0 -lpango-1.0 -lcairo -lgdk-x11-2.0 -lgdk_pixbuf-2.0 -lgobject-2.0 -lgthread-2.0 -lglib-2.0"

# using clang requires higher version of libstdc++, than provided in staticdeps, so remove it
    rm $STATIC_DEPS/lib/aarch64-linux-gnu/libstdc*
    rm $AP/ctype.h
else
    echo unknown arch $ARCH
    exit 1
fi

if [[ "$(uname -m)" == "$ARCH" ]]; then
    export LD_LIBRARY_PATH=$LIBRARY_PATH
fi

# GTK for the CocoaUI plugin (--enable-cocoaui-gtk3 below), which needs GTK >= 3.24 (static-deps has 3.10.8 for gtkui).
if [ -d "$GTK_ROOT_324" ]; then
    echo "CocoaUI: using GTK 3.24 from $GTK_ROOT_324"
    export GTK3_324_CFLAGS GTK3_324_LIBS
    COCOAUI_FLAG=--enable-cocoaui-gtk3
else
    # The static builds use only static-deps, never the system's GTK. Until static-deps has GTK 3.24, CocoaUI is skipped.
    echo "CocoaUI: no $GTK_ROOT_324 in static-deps, CocoaUI is NOT built"
    unset GTK3_324_CFLAGS GTK3_324_LIBS
    COCOAUI_FLAG=
fi

# static-deps build contains some dynamic libs which we don't want.
# Delete them, so that libtool will always link static libs.
find $STATIC_DEPS/lib/ -type f -name "*libcddb*so*" -o -name "*sndfile*so*" -o -name "*faad*so*" -o -name "*opencore*so*" -o -name "*libz*so*" -o -name "*libzip*so*" -o -name "*libav*so*" -o -name "*libopus*so*" -o -name "*dbus*so*" -o -name "*libexpat*so*" -o -name "*libmad*so*" -o -name "*libmpg123*so*" -o -name "*wavpack*so*" -o -name "*samplerate*so*" | xargs -r rm

# setup apgcc environment
cd external/apbuild
if [[ "$(uname -m)" == "$ARCH" ]]; then
    BUILDLIST_ARCH=$ARCH ./buildlist.py || exit 1
fi
./apinit || exit 1
cd ../../
export APBUILD_STATIC_LIBGCC=1
export APBUILD_CXX1=1
export APGCC_USE_CLANG=1
export CC=$AP/apgcc
export CXX=$AP/apgcc
export OBJC=$AP/apgcc

./autogen.sh || exit 1

CFLAGS="$CFLAGS -D_FORTIFY_SOURCE=0"

if $DEBUG; then
    CFLAGS="$CFLAGS -O0 -g"
else
    CFLAGS="$CFLAGS -O3"
fi

CXXFLAGS=$CFLAGS
LDFLAGS="$LDFLAGS -Wl,--build-id"

# COCOAUI_FLAG is explicit (see above), so configure fails when GTK 3.24 is missing, instead of silently skipping the plugin.
# OBJCFLAGS: the Objective-C sources of CocoaUI need the static-deps include path too (libdispatch).
./configure CFLAGS="$CFLAGS" CXXFLAGS="$CXXFLAGS" OBJCFLAGS="$CFLAGS" LDFLAGS="$LDFLAGS" $CONFIGURE_FLAGS $COCOAUI_FLAG --enable-staticlink --prefix=/opt/deadbeef || {
    # store failed config.log in portable dir, which is mapped to
    # docker-artifacts when using docker.
    cp config.log ./portable/
    cp config.h ./portable/
    cp config.h.in ./portable/
    exit 1
}
sed -i 's/-lstdc++ -lm -lgcc_s -lc -lgcc_s/-lm -lc/g' libtool
sed -i 's/hardcode_into_libs=yes/hardcode_into_libs=no/g' libtool
make clean
make V=1 -j8 DESTDIR=${ORIGIN}/static/$ARCH/deadbeef-$VERSION || exit 1
export DESTDIR=${ORIGIN}/static/$ARCH/deadbeef-$VERSION

make DESTDIR=$DESTDIR install || exit 1
mkdir -p $LIBRARY_PATH
cp -r $LIBRARY_PATH/libBlocksRuntime.so* $DESTDIR/opt/deadbeef/lib/
cp -r $LIBRARY_PATH/libdispatch.so* $DESTDIR/opt/deadbeef/lib/
cp -r $LIBRARY_PATH/libcurl.so* $DESTDIR/opt/deadbeef/lib/
cp -r $LIBRARY_PATH/libmbed*.so* $DESTDIR/opt/deadbeef/lib/

# The runtime of CocoaUI has no objc_msg_lookup_sender, which old clang (10 and 12 of Ubuntu 20.04) emits for
# -fobjc-runtime=gnustep-2.0: the plugin would build, and then fail to load. clang 18 emits objc_msgSend.
if [ -n "$COCOAUI_FLAG" ] && nm -D $DESTDIR/opt/deadbeef/lib/deadbeef/ddb_gui_cocoaui_GTK3.so | grep -q " U objc_msg_lookup_sender"; then
    echo "CocoaUI was built with a clang too old for it (objc_msg_lookup_sender), use clang 18 or newer"
    exit 1
fi

# Check that all built plugins are linked against glibc version 2.17 max
find $DESTDIR/opt/deadbeef -type f -name "*.so" | while read i ; do ./scripts/glibc-check.sh "$i" "2.17"; done

MACHINE_TYPE="$(uname -m)"
if [[ ${MACHINE_TYPE} == 'x86_64' ]]; then
    echo "Building pluginfo tool..."
    cd tools/pluginfo
    make || exit 1
    cd ../../
fi
