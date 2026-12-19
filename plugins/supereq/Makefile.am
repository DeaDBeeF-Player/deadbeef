if HAVE_SUPEREQ
pkglib_LTLIBRARIES = supereq.la
supereq_la_SOURCES =\
	supereq.c\
	libsupereq/Equ.cpp\
	libsupereq/Equ.h\
	libsupereq/Fftsg_fl.c\
	libsupereq/paramlist.hpp

supereqpath=@top_srcdir@/plugins/supereq
supereq_la_CFLAGS = $(CFLAGS) -std=c99 -DUSE_OOURA -I@top_srcdir@/include -I$(supereqpath)/libsupereq
supereq_la_CXXFLAGS = $(CXXFLAGS) -fno-exceptions -fno-rtti -fno-unwind-tables -DUSE_OOURA -I@top_srcdir@/include -I$(supereqpath)/libsupereq

# Only supereq_load is exported. For C++ libtool passes -export-symbols-regex as -retain-symbols-file, which does not
# restrict the dynamic symbols, so a linker version script is used.
supereq_la_LDFLAGS = -module -avoid-version -Wl,--version-script=$(srcdir)/supereq.map -lm $(NOCPPLIB)
EXTRA_DIST = supereq.map

supereq_la_LIBADD = $(LDADD)
endif
