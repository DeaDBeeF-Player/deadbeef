if not build['medialib']
    subdir_done()
endif

# The inotify backend is the Linux one; the stub is for Windows, the .m for macOS
shared_library('medialib',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '--exclude', 'medialibfilesystem_stub.c',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    dependencies: [plugin_export['medialib'], shared_dep, deps['jansson'], deps['dispatch']],
    override_options: ['c_std=c99'])

install_headers('medialib.h', install_dir: ddb_sdkdir)
