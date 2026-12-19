if not build['sndfile']
    subdir_done()
endif

shared_library('sndfile',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['sndfile'], deps['sndfile']],
    override_options: ['c_std=c99'])
