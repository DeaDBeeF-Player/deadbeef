if not build['flac']
    subdir_done()
endif

flac_args = []
flac_deps = [plugin_export['flac'], shared_dep, deps['flac']]
# tag editing of Ogg FLAC
if build['liboggedit']
    flac_args += '-DUSE_OGGEDIT=1'
    flac_deps += [liboggedit_dep, deps['ogg']]
endif

shared_library('flac',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    kwargs: plugin_kwargs,
    c_args: flac_args,
    include_directories: ddb_inc,
    dependencies: flac_deps,
    override_options: ['c_std=c99'])
