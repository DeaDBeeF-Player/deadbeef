if not build['alac']
    subdir_done()
endif

# libfaad is not used, autotools linked it (the same FAAD2_LIBS as aac)
alac_deps = [plugin_export['alac'], shared_dep]
if deps['faad'].found()
    alac_deps += deps['faad']
endif

shared_library('alac',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    dependencies: alac_deps,
    override_options: ['c_std=c99'])
