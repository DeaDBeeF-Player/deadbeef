if not build['portaudio']
    subdir_done()
endif

shared_library('portaudio',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    c_args: '-fblocks',
    dependencies: [plugin_export['portaudio'], deps['portaudio'], deps['dispatch']])
