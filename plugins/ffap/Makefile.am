plugindir = @top_srcdir@/plugins/ffap
EXTRA_DIST = $(plugindir)/x86inc.asm $(plugindir)/ffap_apple_intrin.c $(plugindir)/ffap_apple_intrin.h

if HAVE_FFAP
pkglib_LTLIBRARIES = ffap.la

topsrcdir = @top_srcdir@
NASM=$(topsrcdir)/nasmwrapper.sh
SUFFIXES = .asm

if HAVE_NASM
if APE_USE_NASM
INTEL_SRC=dsputil_nasm.asm
ffap_la_DEPENDENCIES=dsputil_nasm.lo
endif
endif

if APE_USE_AARCH64_ASM
AARCH64_SRC=ffap_dsp_aarch64.S
endif

ffap_la_SOURCES = ffap.c $(INTEL_SRC) $(AARCH64_SRC)

if HAVE_NASM
if APE_USE_NASM
.asm.lo:
	$(LIBTOOL) --tag=CC --mode=compile $(NASM) $(NASM_FLAGS) -I$(srcdir)/ -o $@ $<
endif
endif

ffap_la_LDFLAGS = -module -avoid-version -export-symbols-regex '^ffap_load$$' -lm

ffap_la_CFLAGS = $(CFLAGS) -fPIC -std=c99 -I@top_srcdir@/include
endif
