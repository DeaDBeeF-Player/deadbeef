#!/bin/bash

./scripts/portable_postbuild.sh $@ || exit 1

DEBUG=false

for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        DEBUG=true
        break
    fi
done

# package for distribution
. build_data/VERSION
VERSION=$DDB_VERSION
BUILD=$(<"build_data/VERSION_SUFFIX")
if [[ "$ARCH" == "i686" ]]; then
    echo arch: $ARCH
elif [[ "$ARCH" == "x86_64" ]]; then
    echo arch: $ARCH
elif [[ "$ARCH" == "aarch64" ]]; then
    echo arch: $ARCH
else
    echo unknown arch $ARCH
    exit 1
fi

# main distro
SRCDIR=deadbeef-$VERSION
PLUGDIR=$SRCDIR/plugins
LIBDIR=$SRCDIR/lib
DOCDIR=$SRCDIR/doc
PIXMAPDIR=$SRCDIR/pixmaps
if ! $DEBUG; then
    OUTNAME=deadbeef-static_${VERSION}-${BUILD}_${ARCH}.tar.bz2
else
    OUTNAME=deadbeef-static-debug_${VERSION}-${BUILD}_${ARCH}.tar.bz2
fi

mkdir -p portable_out/build
rm portable_out/build/$OUTNAME

cd portable/$ARCH
# CocoaUI (GTK3) is not built in every configuration, see static_build_meson.sh
COCOAUI_FILES=()
if [ -f $PLUGDIR/ddb_gui_cocoaui_GTK3.so ]; then
    COCOAUI_FILES=($PLUGDIR/ddb_gui_cocoaui_GTK3.so $SRCDIR/cocoaui)
fi
tar jcvf ../../portable_out/build/$OUTNAME\
    $SRCDIR/deadbeef\
    $SRCDIR/deadbeef.png\
    $SRCDIR/icons\
    $DOCDIR\
    $LIBDIR\
    $PLUGDIR/aac.so\
    $PLUGDIR/adplug.so\
    $PLUGDIR/alsa.so\
    $PLUGDIR/artwork.so\
    $PLUGDIR/cdda.so\
    $PLUGDIR/dca.so\
    $PLUGDIR/ddb_gui_GTK2.so\
    $PLUGDIR/ddb_gui_GTK3.so\
    "${COCOAUI_FILES[@]}"\
    $PLUGDIR/ffap.so\
    $PLUGDIR/ffmpeg.so\
    $PLUGDIR/flac.so\
    $PLUGDIR/gme.so\
    $PLUGDIR/hotkeys.so\
    $PLUGDIR/lastfm.so\
    $PLUGDIR/m3u.so\
    $PLUGDIR/mms.so\
    $PLUGDIR/mp3.so\
    $PLUGDIR/musepack.so\
    $PLUGDIR/notify.so\
    $PLUGDIR/nullout.so\
    $PLUGDIR/oss.so\
    $PLUGDIR/shellexec.so\
    $PLUGDIR/shellexecui_gtk2.so\
    $PLUGDIR/shellexecui_gtk3.so\
    $PLUGDIR/sid.so\
    $PLUGDIR/sndfile.so\
    $PLUGDIR/supereq.so\
    $PLUGDIR/tta.so\
    $PLUGDIR/vfs_curl.so\
    $PLUGDIR/vfs_zip.so\
    $PLUGDIR/vorbis.so\
    $PLUGDIR/opus.so\
    $PLUGDIR/vtx.so\
    $PLUGDIR/wavpack.so\
    $PLUGDIR/wildmidi.so\
    $PLUGDIR/psf.so\
    $PLUGDIR/ddb_shn.so\
    $PLUGDIR/ddb_dumb.so\
    $PLUGDIR/converter.so\
    $PLUGDIR/converter_gtk2.so\
    $PLUGDIR/converter_gtk3.so\
    $PLUGDIR/convpresets\
    $PLUGDIR/ui_layouts\
    $PLUGDIR/pulse.so\
    $PLUGDIR/ddb_out_pw.so\
    $PLUGDIR/ddb_dsp_libretro.so\
    $PLUGDIR/dsp_libsrc.so\
    $PLUGDIR/ddb_mono2stereo.so\
    $PLUGDIR/alac.so\
    $PLUGDIR/wma.so\
    $PLUGDIR/rg_scanner.so\
    $PLUGDIR/pltbrowser_gtk2.so\
    $PLUGDIR/pltbrowser_gtk3.so\
    $PLUGDIR/in_sc68.so\
    $PLUGDIR/ddb_soundtouch.so\
    $PLUGDIR/data68\
    $PLUGDIR/medialib.so\
    $PLUGDIR/lyrics_gtk2.so\
    $PLUGDIR/lyrics_gtk3.so\
    $PLUGDIR/mpris.so\
    $PIXMAPDIR\
    $SRCDIR/locale\
    || exit 1

cd ../..
