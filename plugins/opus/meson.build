if not build['opus']
    subdir_done()
endif

shared_library('opus',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['opus'], liboggedit_dep, deps['opus']],
    override_options: ['c_std=c99'])
