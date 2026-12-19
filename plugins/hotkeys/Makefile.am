if HAVE_HOTKEYS
pkglib_LTLIBRARIES = hotkeys.la
hotkeys_la_SOURCES = hotkeys.c hotkeys.h
hotkeys_la_LDFLAGS = -module -avoid-version -export-symbols-regex '^hotkeys_load$$'

EXTRA_hotkeys_la_SOURCES = keysyms.inc

hotkeys_la_LIBADD = $(LDADD) $(HOTKEYS_LIBS) ../../shared/libparser.la
hotkeys_la_CFLAGS = $(CFLAGS) $(HOTKEYS_CFLAGS) -std=c99 -I@top_srcdir@/include
endif
