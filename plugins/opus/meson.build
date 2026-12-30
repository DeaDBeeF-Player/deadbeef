if not build['opus']
    subdir_done()
endif

opus_deps = [plugin_export['opus'], liboggedit_dep, deps['opus'], deps['m']]
# a DLL has to resolve everything: liboggedit needs libogg
if is_windows
    opus_deps += deps['ogg']
endif

shared_library('opus',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: opus_deps,
    override_options: ['c_std=c99'])
