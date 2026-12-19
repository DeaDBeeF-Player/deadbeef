if not build['aac']
    subdir_done()
endif

# aac_decoder_fdk.c is for the premake build
shared_library('aac',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '--exclude', 'aac_decoder_fdk.c',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    dependencies: [plugin_export['aac'], shared_dep, deps['faad']],
    override_options: ['c_std=c99'])
