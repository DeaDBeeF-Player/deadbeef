if not build['wavpack']
    subdir_done()
endif

shared_library('wavpack',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['wavpack'], deps['wavpack']],
    override_options: ['c_std=c99'])
