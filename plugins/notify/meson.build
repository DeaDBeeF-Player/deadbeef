if not build['notify']
    subdir_done()
endif

notify_deps = [plugin_export['notify'], tinytext_dep, deps['dbus'], deps['notify_glib'], deps['dispatch']]
# -pthread came from the flags of the distribution's GLib libraries; static builds didn't have it
if not staticlink
    notify_deps += deps['threads']
endif

shared_library('notify',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: notify_deps,
    override_options: ['c_std=c99'],
    install_rpath: tinytext_plugin_rpath)
