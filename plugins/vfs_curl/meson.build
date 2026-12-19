if not build['vfs_curl']
    subdir_done()
endif

shared_library('vfs_curl',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['vfs_curl'], deps['curl'], deps['threads']],
    override_options: ['c_std=c99'])
