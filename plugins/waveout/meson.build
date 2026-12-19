if not build['waveout']
    subdir_done()
endif

shared_library('waveout',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    link_args: ['-lwinmm', '-lksuser'],
    # threads: nanosleep is in winpthreads
    dependencies: [plugin_export['waveout'], deps['threads']])
