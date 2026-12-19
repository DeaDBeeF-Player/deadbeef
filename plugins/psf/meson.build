if not build['psf']
    subdir_done()
endif

# Excluded: files which are #included by others, and the unused ones of the SDK (arm7thumb.c, peops2/xa.c, the
# m68k code generator)
psf_sources = files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'aosdk/**/*.c',
    '--exclude', 'aosdk/eng_dsf/aicalfo.c',
    '--exclude', 'aosdk/eng_dsf/arm7memil.c',
    '--exclude', 'aosdk/eng_dsf/arm7thumb.c',
    '--exclude', 'aosdk/eng_psf/peops/adsr.c',
    '--exclude', 'aosdk/eng_psf/peops/dma.c',
    '--exclude', 'aosdk/eng_psf/peops/registers.c',
    '--exclude', 'aosdk/eng_psf/peops/reverb.c',
    '--exclude', 'aosdk/eng_psf/peops2/adsr2.c',
    '--exclude', 'aosdk/eng_psf/peops2/reverb2.c',
    '--exclude', 'aosdk/eng_psf/peops2/xa.c',
    '--exclude', 'aosdk/eng_ssf/m68k_in.c',
    '--exclude', 'aosdk/eng_ssf/m68kmake.c',
    '--exclude', 'aosdk/eng_ssf/scsplfo.c',
    check: true).stdout().splitlines())

# No -std
shared_library('psf',
    psf_sources,
    kwargs: plugin_kwargs,
    include_directories: [include_directories('aosdk', '..', 'aosdk/eng_ssf', 'aosdk/eng_qsf', 'aosdk/eng_dsf'),
        ddb_inc],
    c_args: ['-Wall', '-DHAS_PSXCPU=1'],
    dependencies: [plugin_export['psf'], deps['zlib'], deps['m']])
