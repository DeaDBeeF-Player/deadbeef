#!/bin/bash
# Lays out portable/<arch>/deadbeef-<version> from the install tree of the static build,
# static/<arch>/deadbeef-<version> (see static_build_meson.sh), and strips it, unless called with --debug.
set -e

echo "portable_postbuild.sh for arch $ARCH..."

. build_data/VERSION
VERSION=$DDB_VERSION
OSTYPE=`uname -s`
if [[ "$ARCH" != "i686" && "$ARCH" != "x86_64" && "$ARCH" != "aarch64" ]]; then
    echo unknown arch $ARCH
    exit -1
fi
echo arch: $ARCH

DEBUG=false

for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        DEBUG=true
        break
    fi
done

# the installed player, with the prefix of the static build
INDIR=static/$ARCH/deadbeef-$VERSION/opt/deadbeef
INPLUGDIR=$INDIR/lib/deadbeef
INDATADIR=$INDIR/share/deadbeef

OUTDIR=portable/$ARCH/deadbeef-$VERSION
PLUGDIR=$OUTDIR/plugins
DOCDIR=$OUTDIR/doc
PIXMAPDIR=$OUTDIR/pixmaps
echo OUTDIR=$OUTDIR

if [ ! -x $INDIR/bin/deadbeef ]; then
    echo "No $INDIR/bin/deadbeef: run scripts/static_build_meson.sh first"
    exit 1
fi

rm -rf "$OUTDIR"

mkdir -p $PLUGDIR
mkdir -p $DOCDIR
mkdir -p $PIXMAPDIR

cp $INDIR/bin/deadbeef $OUTDIR

for i in converter pltbrowser shellexecui lyrics ; do
    if [ -f $INPLUGDIR/${i}_gtk2.so ]; then
        cp $INPLUGDIR/${i}_gtk2.so $PLUGDIR/
    else
        echo $INPLUGDIR/${i}_gtk2.so not found
    fi
    if [ -f $INPLUGDIR/${i}_gtk3.so ]; then
        cp $INPLUGDIR/${i}_gtk3.so $PLUGDIR/
    else
        echo $INPLUGDIR/${i}_gtk3.so not found
    fi

    if [ -f $INPLUGDIR/$i.fallback.so ]; then
        cp $INPLUGDIR/$i.fallback.so $PLUGDIR/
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
    if [ -f $INPLUGDIR/$i.so ]; then
        cp $INPLUGDIR/$i.so $PLUGDIR/
    elif [ -f $INPLUGDIR/ddb_$i.so ]; then
        cp $INPLUGDIR/ddb_$i.so $PLUGDIR/
    else
        echo $INPLUGDIR/$i.so not found
    fi
done

for i in ddb_gui_GTK2 ddb_gui_GTK3 ; do
    if [ -f $INPLUGDIR/$i.so ]; then
        cp $INPLUGDIR/$i.so $PLUGDIR/
    else
        echo $INPLUGDIR/$i.so not found
    fi
done

# CocoaUI on GTK3 (ApeKitten): linked dynamically against the GTK >= 3.24 of the user's system, the portable build keeps
# working with gtkui when it can't be loaded. Its resources are found relative to the pixmaps directory: the PDF images in
# pixmaps/, the rest in cocoaui/. Its ApeKitten library is one of the "dynamic libs" below.
if [ -f $INPLUGDIR/ddb_gui_cocoaui_GTK3.so ]; then
    cp $INPLUGDIR/ddb_gui_cocoaui_GTK3.so $PLUGDIR/
    cp $INDATADIR/pixmaps/*.pdf $PIXMAPDIR/
    cp -r $INDATADIR/cocoaui $OUTDIR/
else
    echo $INPLUGDIR/ddb_gui_cocoaui_GTK3.so not found
fi

cp $INPLUGDIR/ddb_out_pw.so $PLUGDIR/
cp $INPLUGDIR/ddb_dsp_libretro.so $PLUGDIR/

#pixmaps

for i in pause_16.png play_16.png noartwork.png buffering_16.png; do
    cp $INDATADIR/pixmaps/$i $PIXMAPDIR/
done

# docs
for i in ChangeLog help.txt COPYING.GPLv2 COPYING.LGPLv2.1 about.txt translators.txt; do
    cp $INDIR/share/doc/deadbeef/$i $DOCDIR/
done

# icon: the player knows a portable folder by deadbeef.png, and gtkui shows it; CocoaUI finds all sizes in icons/hicolor
cp $INDIR/share/icons/hicolor/32x32/apps/deadbeef.png $OUTDIR/
mkdir -p $OUTDIR/icons
cp -r $INDIR/share/icons/hicolor $OUTDIR/icons/

# converter presets
cp -r $INPLUGDIR/convpresets $PLUGDIR/

# gtkui built-in ui layouts
mkdir -p $PLUGDIR/ui_layouts
cp $INPLUGDIR/ui_layouts/*.ddblayout $PLUGDIR/ui_layouts/

# sc68data
cp $INPLUGDIR/in_sc68.so $PLUGDIR/
mkdir -p $PLUGDIR/data68/Replay
cp $INPLUGDIR/data68/Replay/*.bin $PLUGDIR/data68/Replay/

# dynamic libs: ApeKitten, and the ones from static-deps with their version symlinks
mkdir -p $OUTDIR/lib
cp -P $INDIR/lib/*.so* $OUTDIR/lib/

# translations (none are installed by a build without NLS)
mkdir -p $OUTDIR/locale
for i in $INDIR/share/locale/*/LC_MESSAGES/deadbeef.mo ; do
    [ -f "$i" ] || continue
    base=${i#$INDIR/share/locale/}
    base=${base%%/*}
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
