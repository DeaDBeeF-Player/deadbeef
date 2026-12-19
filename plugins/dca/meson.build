if not build['dca']
    subdir_done()
endif

# dcadec.c (the command line decoder of libdca) is not used
shared_library('dca',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'libdca/*.c', '--exclude', 'dcadec.c',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('libdca'), ddb_inc],
    dependencies: [plugin_export['dca'], deps['m']],
    override_options: ['c_std=c99'])
