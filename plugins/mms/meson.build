if not build['mms']
    subdir_done()
endif

shared_library('mms',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'libmms/*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: plugin_export['mms'],
    override_options: ['c_std=c99'])
