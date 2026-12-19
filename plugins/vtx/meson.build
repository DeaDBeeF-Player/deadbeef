if not build['vtx']
    subdir_done()
endif

shared_library('vtx',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'libayemu/*.c',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('libayemu'), ddb_inc],
    dependencies: plugin_export['vtx'],
    override_options: ['c_std=c99'])
