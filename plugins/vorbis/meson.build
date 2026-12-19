if not build['vorbis']
    subdir_done()
endif

shared_library('vorbis',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['vorbis'], liboggedit_dep, deps['vorbis'], deps['m']],
    override_options: ['c_std=c99'])
