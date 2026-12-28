if not build['m3u']
    subdir_done()
endif

shared_library('m3u',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['m3u'], shared_dep, deps['m']],
    override_options: ['c_std=c99'])
