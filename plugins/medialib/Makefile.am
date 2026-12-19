if HAVE_MEDIALIB
pkglib_LTLIBRARIES = medialib.la

medialib_la_SOURCES =\
	medialib.c\
	medialib.h\
	medialibcommon.c\
	medialibcommon.h\
	medialibdb.c\
	medialibdb.h\
	medialibfilesystem.h\
	medialibfilesystem_inotify.c\
	medialibscanner.c\
	medialibscanner.h\
	medialibsource.c\
	medialibsource.h\
	medialibstate.c\
	medialibstate.h\
	medialibtree.c\
	medialibtree.h\
	scriptable_tfquery.c\
	scriptable_tfquery.h

medialib_la_LDFLAGS = -module -avoid-version -export-symbols-regex '^medialib_load$$'

medialib_la_LIBADD = $(LDADD) ../../shared/scriptable/libscriptable.la ../../shared/libgrowablebuffer.la ../../shared/libpluginsettings.la ../../shared/libparser.la $(JANSSON_LIBS) $(DISPATCH_LIBS)
medialib_la_CFLAGS = $(CFLAGS) -std=c99 -fPIC $(JANSSON_CFLAGS) $(DISPATCH_CFLAGS) -I@top_srcdir@/include -I@top_srcdir@/shared

sdkdir = $(pkgincludedir)
sdk_HEADERS = medialib.h

endif
