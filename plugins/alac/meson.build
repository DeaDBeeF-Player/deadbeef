if not build['alac']
    subdir_done()
endif

# The sources don't use libfaad, but the plugin is linked with it when it is found, as aac is
alac_deps = [plugin_export['alac'], shared_dep]
if deps['faad'].found()
    alac_deps += deps['faad']
endif

shared_library('alac',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    dependencies: alac_deps,
    override_options: ['c_std=c99'])
