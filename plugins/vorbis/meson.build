if not build['vorbis']
    subdir_done()
endif

vorbis_deps = [plugin_export['vorbis'], liboggedit_dep, deps['vorbis'], deps['m']]
# a DLL has to resolve everything: liboggedit needs libogg
if is_windows
    vorbis_deps += deps['ogg']
endif

shared_library('vorbis',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: vorbis_deps,
    override_options: ['c_std=c99'])
