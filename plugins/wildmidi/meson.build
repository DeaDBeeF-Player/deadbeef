if not build['wildmidi']
    subdir_done()
endif

# src/wildmidi.c is the command line player
shared_library('wildmidi',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'src/*.c', '--exclude=src/wildmidi.c',
        check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('include'), ddb_inc],
    c_args: ['-DWILDMIDI_VERSION="0.2.2"', '-DWILDMIDILIB_VERSION="0.2.2"',
        '-DTIMIDITY_CFG="/etc/timidity.conf"'],
    dependencies: [plugin_export['wildmidi'], shared_dep, tinytext_dep, deps['m']],
    override_options: ['c_std=c99'],
    install_rpath: tinytext_plugin_rpath)
