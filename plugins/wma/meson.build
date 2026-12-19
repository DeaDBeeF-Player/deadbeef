if not build['wma']
    subdir_done()
endif

shared_library('wma',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'libasf/*.c', 'libwma/*.c',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('.'), ddb_inc],
    dependencies: plugin_export['wma'],
    override_options: ['c_std=c99'])
