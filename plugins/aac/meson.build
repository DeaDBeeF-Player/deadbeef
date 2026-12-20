if not build['aac']
    subdir_done()
endif

# aac_decoder_fdk.c is not built: nothing opens that decoder, and FDK is not a dependency of the plugin
shared_library('aac',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '--exclude=aac_decoder_fdk.c',
        check: true).stdout().split()),
    kwargs: plugin_kwargs,
    dependencies: [plugin_export['aac'], shared_dep, deps['faad']],
    override_options: ['c_std=c99'])
