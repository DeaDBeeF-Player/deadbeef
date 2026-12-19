if not build['dsp_src']
    subdir_done()
endif

shared_library('dsp_libsrc',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['dsp_libsrc'], deps['samplerate']],
    override_options: ['c_std=c99'])
