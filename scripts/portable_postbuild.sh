#!/bin/bash
set -e

echo "portable_postbuild.sh for arch $ARCH..."

. build_data/VERSION
VERSION=$DDB_VERSION
OSTYPE=`uname -s`
if [[ "$ARCH" == "i686" ]]; then
    echo arch: $ARCH
    STATIC_DEPS=static-deps/lib-i686
elif [[ "$ARCH" == "x86_64" ]]; then
    echo arch: $ARCH
    STATIC_DEPS=static-deps/lib-x86-64
elif [[ "$ARCH" == "aarch64" ]]; then
    echo arch: $ARCH
    STATIC_DEPS=static-deps/lib-aarch64
else
    echo unknown arch $ARCH
    exit -1
fi

DEBUG=false

for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        DEBUG=true
        break
    fi
done

OUTDIR=portable/$ARCH/deadbeef-$VERSION
PLUGDIR=$OUTDIR/plugins
DOCDIR=$OUTDIR/doc
PIXMAPDIR=$OUTDIR/pixmaps
echo OUTDIR=$OUTDIR

rm -rf $OUTDIR

mkdir -p $PLUGDIR
mkdir -p $DOCDIR
mkdir -p $PIXMAPDIR

cp src/deadbeef $OUTDIR

for i in converter pltbrowser shellexecui lyrics ; do
    if [ -f ./plugins/$i/.libs/${i}_gtk2.so ]; then
        cp ./plugins/$i/.libs/${i}_gtk2.so $PLUGDIR/
    else
        echo ./plugins/$i/.libs/$i_gtk2.so not found
    fi
    if [ -f ./plugins/$i/.libs/${i}_gtk3.so ]; then
        cp ./plugins/$i/.libs/${i}_gtk3.so $PLUGDIR/
    else
        echo ./plugins/$i/.libs/$i_gtk3.so not found
    fi

    if [ -f ./plugins/$i/.libs/$i.fallback.so ]; then
        cp ./plugins/$i/.libs/$i.fallback.so $PLUGDIR/
    fi
done

for i in nullout cdda flac alsa mp3 hotkeys vtx \
     ffap ffmpeg wavpack vorbis opus oss vfs_curl \
     lastfm sid adplug sndfile alac mpris \
     supereq gme dumb notify musepack wildmidi \
     tta dca aac mms shn psf shellexec vfs_zip \
     m3u converter pulse dsp_libsrc mono2stereo \
     wma rg_scanner soundtouch artwork medialib\
     ; do
    if [ -f ./plugins/$i/.libs/$i.so ]; then
        cp ./plugins/$i/.libs/$i.so $PLUGDIR/
    elif [ -f ./plugins/$i/$i.so ]; then
        cp ./plugins/$i/$i.so $PLUGDIR/
    elif [ -f ./plugins/$i/.libs/ddb_$i.so ]; then
        cp ./plugins/$i/.libs/ddb_$i.so $PLUGDIR/
    else
        echo ./plugins/$i/.libs/$i.so not found
    fi
done

if [ -f ./plugins/gtkui/.libs/ddb_gui_GTK2.so ]; then
    cp ./plugins/gtkui/.libs/ddb_gui_GTK2.so $PLUGDIR/
else
    echo ./plugins/gtkui/.libs/ddb_gui_GTK2.so not found
fi

if [ -f ./plugins/gtkui/.libs/ddb_gui_GTK3.so ]; then
    cp ./plugins/gtkui/.libs/ddb_gui_GTK3.so $PLUGDIR/
else
    echo ./plugins/gtkui/.libs/ddb_gui_GTK3.so not found
fi

# CocoaUI on GTK3 (ApeKitten): linked dynamically against the GTK >= 3.24 of the user's system, the portable build keeps
# working with gtkui when it can't be loaded. Its resources are found relative to the pixmaps directory: the PDF images in
# pixmaps/, the rest in cocoaui/ (see plugins/cocoaui/Makefile.am: cocoauipdfimages_DATA, cocoauires_DATA).
if [ -f ./plugins/cocoaui/.libs/ddb_gui_cocoaui_GTK3.so ]; then
    cp ./plugins/cocoaui/.libs/ddb_gui_cocoaui_GTK3.so $PLUGDIR/ || exit 1
    # the ApeKitten library of the plugin, found through the rpath relative to the plugin (see the "dynamic libs" below)
    mkdir -p $OUTDIR/lib
    cp ./shared/.libs/libapekitten-gtk3.so $OUTDIR/lib/ || exit 1
    cp ./plugins/cocoaui/images/*.pdf $PIXMAPDIR/ || exit 1
    COCOAUIDIR=$OUTDIR/cocoaui
    mkdir -p $COCOAUIDIR/UILayouts
    cp ./plugins/cocoaui/help-cocoa.txt ./osx/Credits.rtf ./ChangeLog ./COPYING.GPLv2 ./COPYING.LGPLv2.1 $COCOAUIDIR/ || exit 1
    cp ./plugins/cocoaui/DesignMode/UILayouts/*.ddblayout $COCOAUIDIR/UILayouts/ || exit 1
else
    echo ./plugins/cocoaui/.libs/ddb_gui_cocoaui_GTK3.so not found
fi

cp ./external/ddb_output_pw/.libs/ddb_out_pw.so $PLUGDIR/
cp ./external/ddb_dsp_libretro/.libs/ddb_dsp_libretro.so $PLUGDIR/

#pixmaps

for i in pause_16.png play_16.png noartwork.png buffering_16.png; do
    cp ./pixmaps/$i $PIXMAPDIR/
done

# docs
for i in ChangeLog help.txt COPYING.GPLv2 COPYING.LGPLv2.1 about.txt translators.txt; do
    cp ./$i $DOCDIR/
done

# icon
cp ./icons/32x32/deadbeef.png $OUTDIR/

# converter presets
cp -r plugins/converter/convpresets $OUTDIR/plugins/

# gtkui built-in ui layouts
mkdir -p $OUTDIR/plugins/ui_layouts
cp plugins/gtkui/ui_layouts/*.ddblayout $OUTDIR/plugins/ui_layouts/

# sc68data
cp -r plugins/sc68/.libs/in_sc68.so $OUTDIR/plugins/
mkdir -p  $OUTDIR/plugins/data68/Replay
cp -r plugins/sc68/libsc68/file68/data68/Replay/*.bin $OUTDIR/plugins/data68/Replay/

# dynamic libs
mkdir -p $OUTDIR/lib
cp -r $STATIC_DEPS/lib/libBlocksRuntime.so* $OUTDIR/lib/
cp -r $STATIC_DEPS/lib/libdispatch.so* $OUTDIR/lib/
cp -r $STATIC_DEPS/lib/libcurl.so* $OUTDIR/lib/
cp -r $STATIC_DEPS/lib/libmbed*.so* $OUTDIR/lib/

# translations
mkdir -p $OUTDIR/locale
for i in po/*.gmo ; do
    base=`basename po/$i .gmo`
    mkdir -p $OUTDIR/locale/$base/LC_MESSAGES
    cp $i $OUTDIR/locale/$base/LC_MESSAGES/deadbeef.mo
done

if ! $DEBUG; then
# strip
    if [ $OSTYPE != 'Darwin' ];then
        ${STRIP:-strip} --strip-unneeded $OUTDIR/deadbeef
        for i in $PLUGDIR/*.so ; do ${STRIP:-strip} --strip-unneeded $i ; done
        # dynamic libs (ApeKitten, and the ones from static-deps): the version symlinks (libcurl.so -> libcurl.so.4)
        # are skipped, strip would replace them with copies
        for i in $OUTDIR/lib/*.so* ; do
            if [ -f $i ] && [ ! -L $i ]; then
                ${STRIP:-strip} --strip-unneeded $i
            fi
        done
    fi
fi
