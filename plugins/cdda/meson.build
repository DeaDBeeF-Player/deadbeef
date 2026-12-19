if not build['cdda']
    subdir_done()
endif

cdda_deps = [plugin_export['cdda'], deps['cdda']]
if build['cdda_paranoia']
    cdda_deps += deps['cdda_paranoia']
endif

shared_library('cdda',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: cdda_deps,
    override_options: ['c_std=c99'])
