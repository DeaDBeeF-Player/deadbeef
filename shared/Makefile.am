SUBDIRS = analyzer scope spectrogram vectorscope scriptable undo filereader

noinst_LTLIBRARIES = libmp4tagutil.la libtrkpropertiesutil.la libeqpreset.la libctmap.la libdeletefromdisk.la libplpaste.la librelocate.la libtftintutil.la libgrowablebuffer.la libpluginsettings.la libparser.la

libmp4tagutil_la_SOURCES = mp4tagutil.h mp4tagutil.c
libmp4tagutil_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/external/mp4p/include -I@top_srcdir@/include

libtrkpropertiesutil_la_SOURCES = trkproperties_shared.h trkproperties_shared.c
libtrkpropertiesutil_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

libeqpreset_la_SOURCES = eqpreset.h eqpreset.c
libeqpreset_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

libctmap_la_SOURCES = ctmap.h ctmap.c
libctmap_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

libdeletefromdisk_la_SOURCES = deletefromdisk.h deletefromdisk.c
libdeletefromdisk_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

libplpaste_la_SOURCES = plpaste.h plpaste.c
libplpaste_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

librelocate_la_SOURCES = relocate.h relocate.c
librelocate_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

libtftintutil_la_SOURCES = tftintutil.h tftintutil.c
libtftintutil_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

libgrowablebuffer_la_SOURCES = growableBuffer.h growableBuffer.c
libgrowablebuffer_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

libpluginsettings_la_SOURCES = pluginsettings.h pluginsettings.c
libpluginsettings_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include


libparser_la_SOURCES = parser.h parser.c
libparser_la_CFLAGS = -fPIC -std=c99 -I@top_srcdir@/include

# ApeKitten: Objective-C runtime, Foundation and AppKit on top of GTK3 or GTK4 (external/ApeKitten), used by the
# CocoaUI plugins (plugins/cocoaui). A dynamic library per GTK version, libapekitten-gtk3.so and libapekitten-gtk4.so,
# installed to $(libdir) like the other dynamic libraries which the plugins use (libdispatch, libcurl), and found by the
# plugins through the $ORIGIN-relative rpath in the static builds (scripts/static_build.sh).
#
# The two libraries have the same sources, except for the files of AppKit/gtk3 or AppKit/gtk4 (the same lists as in
# external/ApeKitten/Makefile). Both are named in _SOURCES below, so "make dist" takes the files of both backends
# whatever configure chose.
# Only the ApeKitten headers and sources are used, the submodule's own Makefile is not involved.

apekitten_path = $(top_srcdir)/external/ApeKitten

OBJC_RUNTIME_FLAGS = -fobjc-runtime=gnustep-2.0 -fobjc-arc -fblocks
APEKITTEN_INCLUDES = \
	-I$(apekitten_path)/runtime \
	-I$(apekitten_path)/ApeKitten \
	-I/usr/local/include

apekitten_common_sources = \
	../external/ApeKitten/runtime/objc_runtime.c \
	../external/ApeKitten/runtime/dispatch_glib_bridge.c \
	../external/ApeKitten/ApeKitten/Foundation/Foundation.m \
	../external/ApeKitten/ApeKitten/Foundation/NSCollections.m \
	../external/ApeKitten/ApeKitten/Foundation/NSServices.m \
	../external/ApeKitten/ApeKitten/Foundation/NSKeyedArchiver.m \
	../external/ApeKitten/ApeKitten/Foundation/NSFoundationNet.m \
	../external/ApeKitten/ApeKitten/Foundation/NSExtra.m \
	../external/ApeKitten/ApeKitten/Foundation/NSKeyValueObserving.m \
	../external/ApeKitten/ApeKitten/CoreGraphics/CoreGraphics.m \
	../external/ApeKitten/ApeKitten/PDF/pdficon.c \
	../external/ApeKitten/ApeKitten/PDF/pdficon_content.c \
	../external/ApeKitten/ApeKitten/PDF/pdficon_flate.c \
	../external/ApeKitten/ApeKitten/PDF/pdficon_cg.m \
	../external/ApeKitten/ApeKitten/Metal/Metal.m \
	../external/ApeKitten/ApeKitten/QuartzCore/QuartzCore.m \
	../external/ApeKitten/ApeKitten/MediaPlayer/MediaPlayer.m \
	../external/ApeKitten/ApeKitten/CoreImage/CoreImage.m \
	../external/ApeKitten/ApeKitten/UniformTypeIdentifiers/UniformTypeIdentifiers.m \
	../external/ApeKitten/ApeKitten/AppKit/NSGraphics.m \
	../external/ApeKitten/ApeKitten/AppKit/NSView.m \
	../external/ApeKitten/ApeKitten/AppKit/NSWidgets.m \
	../external/ApeKitten/ApeKitten/AppKit/NSAppKitCore.m \
	../external/ApeKitten/ApeKitten/AppKit/NSAppKitExtra.m \
	../external/ApeKitten/ApeKitten/AppKit/NSAppKitCompat.m \
	../external/ApeKitten/ApeKitten/AppKit/AppKit.m

# The files of one GTK backend: the same list as the "gtk3/*.m" or "gtk4/*.m" of external/ApeKitten/Makefile
apekitten_gtk3_sources = \
	../external/ApeKitten/ApeKitten/AppKit/gtk3/CRDnd.m \
	../external/ApeKitten/ApeKitten/AppKit/gtk3/CRInput.m \
	../external/ApeKitten/ApeKitten/AppKit/gtk3/CRViewWidget.m

apekitten_gtk4_sources = \
	../external/ApeKitten/ApeKitten/AppKit/gtk4/CRViewWidget.m

lib_LTLIBRARIES =

if HAVE_COCOAUI_GTK3
lib_LTLIBRARIES += libapekitten-gtk3.la
endif
if HAVE_COCOAUI_GTK4
lib_LTLIBRARIES += libapekitten-gtk4.la
endif

libapekitten_gtk3_la_SOURCES = $(apekitten_common_sources) $(apekitten_gtk3_sources)
libapekitten_gtk4_la_SOURCES = $(apekitten_common_sources) $(apekitten_gtk4_sources)

# objc_msgSend for the target architecture (configure disables CocoaUI on the others); "make dist" takes both files
if APEKITTEN_ASM_X86_64
libapekitten_gtk3_la_SOURCES += ../external/ApeKitten/runtime/objc_msgSend_x86_64.S
libapekitten_gtk4_la_SOURCES += ../external/ApeKitten/runtime/objc_msgSend_x86_64.S
endif
if APEKITTEN_ASM_AARCH64
libapekitten_gtk3_la_SOURCES += ../external/ApeKitten/runtime/objc_msgSend_aarch64.S
libapekitten_gtk4_la_SOURCES += ../external/ApeKitten/runtime/objc_msgSend_aarch64.S
endif

# -DCR_GTK selects the backend inside the sources (ApeKitten/AppKit/gtk/_cr_gtk.h), for the plugin too
libapekitten_gtk3_la_CFLAGS = $(CFLAGS) -fPIC -DCR_GTK=3 $(APEKITTEN_INCLUDES) $(COCOAUI_GTK3_CFLAGS)
libapekitten_gtk4_la_CFLAGS = $(CFLAGS) -fPIC -DCR_GTK=4 $(APEKITTEN_INCLUDES) $(COCOAUI_GTK4_CFLAGS)
libapekitten_gtk3_la_OBJCFLAGS = $(OBJCFLAGS) -fPIC -DCR_GTK=3 $(OBJC_RUNTIME_FLAGS) $(APEKITTEN_INCLUDES) $(COCOAUI_GTK3_CFLAGS)
libapekitten_gtk4_la_OBJCFLAGS = $(OBJCFLAGS) -fPIC -DCR_GTK=4 $(OBJC_RUNTIME_FLAGS) $(APEKITTEN_INCLUDES) $(COCOAUI_GTK4_CFLAGS)
libapekitten_gtk3_la_CCASFLAGS = $(CCASFLAGS) -fPIC
libapekitten_gtk4_la_CCASFLAGS = $(CCASFLAGS) -fPIC

# No version in the file name: the ABI is private to DeaDBeeF, like the plugins'
libapekitten_gtk3_la_LDFLAGS = -avoid-version -L/usr/local/lib -Wl,-rpath,/usr/local/lib
libapekitten_gtk4_la_LDFLAGS = -avoid-version -L/usr/local/lib -Wl,-rpath,/usr/local/lib
libapekitten_gtk3_la_LIBADD = $(COCOAUI_GTK3_LIBS) -ldispatch -lBlocksRuntime -lcurl -lz -lpthread -lm
libapekitten_gtk4_la_LIBADD = $(COCOAUI_GTK4_LIBS) -ldispatch -lBlocksRuntime -lcurl -lz -lpthread -lm
