if not build['mono2stereo']
    subdir_done()
endif

shared_library('ddb_mono2stereo',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: plugin_export['ddb_mono2stereo'],
    override_options: ['c_std=c99'])
