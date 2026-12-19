if HAVE_ARTWORK
pkglib_LTLIBRARIES = artwork.la

if HAVE_OGG
if HAVE_VORBIS
ogg_def = -DUSE_OGG=1
ogg_libs = $(OGG_LIBS) $(VORBIS_LIBS)
ogg_sources = artwork_ogg.c artwork_ogg.h
endif
endif

if HAVE_OPUS
opus_def = -DUSE_OPUS=1 $(OPUS_CFLAGS)
opus_libs = $(OPUS_LIBS)
opus_sources = artwork_opus.c artwork_opus.h
endif

if ARTWORK_USE_VFS_CURL
artwork_net_cflags = -DUSE_VFS_CURL $(JANSSON_CFLAGS)
artwork_net_libs = $(JANSSON_LIBS)
artwork_net_sources = musicbrainz.c musicbrainz.h albumartorg.c albumartorg.h wos.c wos.h escape.c escape.h
endif

sdkdir = $(pkgincludedir)
sdk_HEADERS = artwork.h

artwork_la_SOURCES = artwork.c artwork.h base64.c base64.h cache.c cache.h artwork_internal.c artwork_internal.h artwork_flac.c artwork_flac.h coverinfo.c coverinfo.h ogg_shared.c ogg_shared.h $(artwork_net_sources) $(ogg_sources) $(opus_sources)

artwork_la_LDFLAGS = -module -avoid-version -export-symbols-regex '^artwork_load$$'

if HAVE_FLAC
FLAC_DEPS=$(FLAC_LIBS)
flac_cflags=-DUSE_METAFLAC $(FLAC_CFLAGS)
endif

artwork_la_CFLAGS = -std=c99  -I@top_srcdir@/external/mp4p/include -I@top_srcdir@/include -I@top_srcdir@/shared $(CFLAGS) $(ARTWORK_CFLAGS) $(flac_cflags) $(artwork_net_cflags) $(ogg_def) $(opus_def) $(DISPATCH_CFLAGS)
artwork_la_LIBADD = $(LDADD) $(ARTWORK_DEPS) $(FLAC_DEPS) $(DISPATCH_LIBS) $(ogg_libs) $(opus_libs) $(artwork_net_libs) ../../shared/libmp4tagutil.la ../../external/libmp4p.la
endif
