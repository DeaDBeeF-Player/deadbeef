if not build['shn']
    subdir_done()
endif

shared_library('ddb_shn',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'libshn/*.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('libshn'), ddb_inc],
    dependencies: [plugin_export['ddb_shn'], deps['m']],
    override_options: ['c_std=c99'])
