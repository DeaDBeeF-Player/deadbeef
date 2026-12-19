if not build['musepack']
    subdir_done()
endif

shared_library('musepack',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['musepack'], deps['m']],
    override_options: ['c_std=c99'])
