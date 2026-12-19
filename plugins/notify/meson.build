if not build['notify']
    subdir_done()
endif

shared_library('notify',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['notify'], deps['dbus'], deps['notify_glib'], deps['dispatch']],
    override_options: ['c_std=c99'])
