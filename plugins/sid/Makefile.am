sidpath=@top_srcdir@/external/libsidplayfp/src
residfppath=@top_srcdir@/external/libresidfp/src

# generated 6502 code, #included by psiddrv.cpp and MUS.cpp
EXTRA_DIST = \
    $(sidpath)/poweron.bin\
    $(sidpath)/psiddrv.bin\
    $(sidpath)/sidtune/sidplayer1.bin\
    $(sidpath)/sidtune/sidplayer2.bin

if HAVE_SID
pkglib_LTLIBRARIES = sid.la
sid_la_SOURCES = plugin.c csid.cpp csid.h sldb.c sldb.h\
    $(sidpath)/Event.h\
    $(sidpath)/EventCallback.h\
    $(sidpath)/EventScheduler.cpp\
    $(sidpath)/EventScheduler.h\
    $(sidpath)/player.cpp\
    $(sidpath)/player.h\
    $(sidpath)/properties.h\
    $(sidpath)/psiddrv.cpp\
    $(sidpath)/psiddrv.h\
    $(sidpath)/reloc65.cpp\
    $(sidpath)/reloc65.h\
    $(sidpath)/romCheck.h\
    $(sidpath)/sidcxx11.h\
    $(sidpath)/sidemu.cpp\
    $(sidpath)/sidemu.h\
    $(sidpath)/sidendian.h\
    $(sidpath)/SidInfoImpl.h\
    $(sidpath)/sidmd5.h\
    $(sidpath)/sidmemory.h\
    $(sidpath)/sidrandom.h\
    $(sidpath)/simpleMixer.cpp\
    $(sidpath)/simpleMixer.h\
    $(sidpath)/stringutils.h\
    $(sidpath)/c64/c64.cpp\
    $(sidpath)/c64/c64.h\
    $(sidpath)/c64/c64cia.h\
    $(sidpath)/c64/c64cpu.h\
    $(sidpath)/c64/c64env.h\
    $(sidpath)/c64/c64sid.h\
    $(sidpath)/c64/c64vic.h\
    $(sidpath)/c64/mmu.cpp\
    $(sidpath)/c64/mmu.h\
    $(sidpath)/c64/Banks/Bank.h\
    $(sidpath)/c64/Banks/ColorRAMBank.h\
    $(sidpath)/c64/Banks/DisconnectedBusBank.h\
    $(sidpath)/c64/Banks/ExtraSidBank.h\
    $(sidpath)/c64/Banks/IOBank.h\
    $(sidpath)/c64/Banks/NullSid.h\
    $(sidpath)/c64/Banks/pla.h\
    $(sidpath)/c64/Banks/SidBank.h\
    $(sidpath)/c64/Banks/SystemRAMBank.h\
    $(sidpath)/c64/Banks/SystemROMBanks.h\
    $(sidpath)/c64/Banks/ZeroRAMBank.h\
    $(sidpath)/c64/CIA/interrupt.cpp\
    $(sidpath)/c64/CIA/interrupt.h\
    $(sidpath)/c64/CIA/mos652x.cpp\
    $(sidpath)/c64/CIA/mos652x.h\
    $(sidpath)/c64/CIA/SerialPort.cpp\
    $(sidpath)/c64/CIA/SerialPort.h\
    $(sidpath)/c64/CIA/timer.cpp\
    $(sidpath)/c64/CIA/timer.h\
    $(sidpath)/c64/CIA/tod.cpp\
    $(sidpath)/c64/CIA/tod.h\
    $(sidpath)/c64/CPU/flags.h\
    $(sidpath)/c64/CPU/mos6510.cpp\
    $(sidpath)/c64/CPU/mos6510.h\
    $(sidpath)/c64/CPU/mos6510debug.cpp\
    $(sidpath)/c64/CPU/mos6510debug.h\
    $(sidpath)/c64/CPU/opcodes.h\
    $(sidpath)/c64/VIC_II/lightpen.h\
    $(sidpath)/c64/VIC_II/mos656x.cpp\
    $(sidpath)/c64/VIC_II/mos656x.h\
    $(sidpath)/c64/VIC_II/sprites.h\
    $(sidpath)/libs/hashlib/config.hpp\
    $(sidpath)/libs/hashlib/core.hpp\
    $(sidpath)/libs/hashlib/md5.hpp\
    $(sidpath)/sidplayfp/sidbuilder.cpp\
    $(sidpath)/sidplayfp/sidbuilder.h\
    $(sidpath)/sidplayfp/SidConfig.cpp\
    $(sidpath)/sidplayfp/SidConfig.h\
    $(sidpath)/sidplayfp/siddefs.h\
    $(sidpath)/sidplayfp/SidInfo.cpp\
    $(sidpath)/sidplayfp/SidInfo.h\
    $(sidpath)/sidplayfp/sidplayfp.cpp\
    $(sidpath)/sidplayfp/sidplayfp.h\
    $(sidpath)/sidplayfp/SidTune.cpp\
    $(sidpath)/sidplayfp/SidTune.h\
    $(sidpath)/sidplayfp/SidTuneInfo.cpp\
    $(sidpath)/sidplayfp/SidTuneInfo.h\
    $(sidpath)/sidplayfp/sidversion.h\
    $(sidpath)/sidtune/MUS.cpp\
    $(sidpath)/sidtune/MUS.h\
    $(sidpath)/sidtune/p00.cpp\
    $(sidpath)/sidtune/p00.h\
    $(sidpath)/sidtune/prg.cpp\
    $(sidpath)/sidtune/prg.h\
    $(sidpath)/sidtune/PSID.cpp\
    $(sidpath)/sidtune/PSID.h\
    $(sidpath)/sidtune/SidTuneBase.cpp\
    $(sidpath)/sidtune/SidTuneBase.h\
    $(sidpath)/sidtune/SidTuneCfg.h\
    $(sidpath)/sidtune/SidTuneInfoImpl.h\
    $(sidpath)/sidtune/SidTuneTools.cpp\
    $(sidpath)/sidtune/SidTuneTools.h\
    $(sidpath)/sidtune/SmartPtr.h\
    $(sidpath)/utils/iniParser.cpp\
    $(sidpath)/utils/iniParser.h\
    $(sidpath)/utils/SidDatabase.cpp\
    $(sidpath)/utils/SidDatabase.h\
    $(sidpath)/builders/residfp-builder/residfp-builder.cpp\
    $(sidpath)/builders/residfp-builder/residfp-emu.cpp\
    $(sidpath)/builders/residfp-builder/residfp-emu.h\
    $(sidpath)/builders/residfp-builder/residfp.h\
    $(sidpath)/builders/sidlite-builder/sidlite-builder.cpp\
    $(sidpath)/builders/sidlite-builder/sidlite-emu.cpp\
    $(sidpath)/builders/sidlite-builder/sidlite-emu.h\
    $(sidpath)/builders/sidlite-builder/sidlite.h\
    $(sidpath)/builders/sidlite-builder/sidlite/ADSR.cpp\
    $(sidpath)/builders/sidlite-builder/sidlite/ADSR.h\
    $(sidpath)/builders/sidlite-builder/sidlite/cw_tables.h\
    $(sidpath)/builders/sidlite-builder/sidlite/Filter.cpp\
    $(sidpath)/builders/sidlite-builder/sidlite/Filter.h\
    $(sidpath)/builders/sidlite-builder/sidlite/filt_tables.h\
    $(sidpath)/builders/sidlite-builder/sidlite/SID.cpp\
    $(sidpath)/builders/sidlite-builder/sidlite/SID.h\
    $(sidpath)/builders/sidlite-builder/sidlite/sl_constants.h\
    $(sidpath)/builders/sidlite-builder/sidlite/sl_defs.h\
    $(sidpath)/builders/sidlite-builder/sidlite/sl_settings.h\
    $(sidpath)/builders/sidlite-builder/sidlite/WavGen.cpp\
    $(sidpath)/builders/sidlite-builder/sidlite/WavGen.h\
    $(residfppath)/array.h\
    $(residfppath)/Dac.cpp\
    $(residfppath)/Dac.h\
    $(residfppath)/EnvelopeGenerator.cpp\
    $(residfppath)/EnvelopeGenerator.h\
    $(residfppath)/ExternalFilter.cpp\
    $(residfppath)/ExternalFilter.h\
    $(residfppath)/Filter.cpp\
    $(residfppath)/Filter.h\
    $(residfppath)/Filter6581.cpp\
    $(residfppath)/Filter6581.h\
    $(residfppath)/Filter8580.cpp\
    $(residfppath)/Filter8580.h\
    $(residfppath)/FilterModelConfig.cpp\
    $(residfppath)/FilterModelConfig.h\
    $(residfppath)/FilterModelConfig6581.cpp\
    $(residfppath)/FilterModelConfig6581.h\
    $(residfppath)/FilterModelConfig8580.cpp\
    $(residfppath)/FilterModelConfig8580.h\
    $(residfppath)/Integrator.h\
    $(residfppath)/Integrator6581.cpp\
    $(residfppath)/Integrator6581.h\
    $(residfppath)/Integrator8580.cpp\
    $(residfppath)/Integrator8580.h\
    $(residfppath)/Limiter.h\
    $(residfppath)/Noise.h\
    $(residfppath)/OpAmp.cpp\
    $(residfppath)/OpAmp.h\
    $(residfppath)/SID.cpp\
    $(residfppath)/SID.h\
    $(residfppath)/siddefs-fp.h\
    $(residfppath)/Spline.cpp\
    $(residfppath)/Spline.h\
    $(residfppath)/State.cpp\
    $(residfppath)/State.h\
    $(residfppath)/version.cc\
    $(residfppath)/Voice.h\
    $(residfppath)/WaveformCalculator.cpp\
    $(residfppath)/WaveformCalculator.h\
    $(residfppath)/WaveformGenerator.cpp\
    $(residfppath)/WaveformGenerator.h\
    $(residfppath)/resample/PassThrough.h\
    $(residfppath)/resample/Resampler.h\
    $(residfppath)/resample/SincResampler.cpp\
    $(residfppath)/resample/SincResampler.h\
    $(residfppath)/resample/TwoPassSincResampler.h\
    $(residfppath)/resample/ZeroOrderResampler.h\
    $(residfppath)/residfp/residfp.cpp\
    $(residfppath)/residfp/residfp.h\
    $(residfppath)/residfp/residfp_defs.h\
    $(residfppath)/residfp/sidversion.h

# Only sid_load is exported. For C++ libtool passes -export-symbols-regex as -retain-symbols-file, which does not
# restrict the dynamic symbols, so a linker version script is used.
sid_la_LDFLAGS = -module -avoid-version -Wl,--version-script=$(srcdir)/sid.map -lm -pthread
EXTRA_DIST += sid.map

sid_la_CFLAGS = $(CFLAGS) -std=c99 -I$(sidpath) -fPIC -I@top_srcdir@/include
# -UHAVE_CONFIG_H: libsidplayfp headers would otherwise include DeaDBeeF's config.h,
# whose PACKAGE_*/VERSION macros conflict with the ones defined below
sid_la_CXXFLAGS = $(CXXFLAGS) -std=c++17 -pthread -UHAVE_CONFIG_H\
    -I$(sidpath) -I$(sidpath)/sidtune -I$(sidpath)/builders/residfp-builder -I$(residfppath)\
    -DHAVE_CXX17 -DHAVE_STRCASECMP=1 -DHAVE_STRNCASECMP=1 -DNDEBUG\
    -DVERSION=\"3.1.2\" -DPACKAGE_NAME=\"libsidplayfp\" -DPACKAGE_VERSION=\"3.1.2\"\
    -DPACKAGE_URL=\"https://github.com/libsidplayfp/libsidplayfp/\"\
    -I@top_srcdir@/include

endif
