if not build['lastfm']
    subdir_done()
endif

shared_library('lastfm',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['lastfm'], deps['curl'], deps['dispatch'], deps['threads']],
    override_options: ['c_std=c99'])
