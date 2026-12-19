if HAVE_NULLOUT
pkglib_LTLIBRARIES = nullout.la
nullout_la_SOURCES = nullout.c
nullout_la_LDFLAGS = -module -avoid-version -export-symbols-regex '^nullout_load$$'
nullout_la_CFLAGS = $(CFLAGS) -I@top_srcdir@/include -std=c99
endif
