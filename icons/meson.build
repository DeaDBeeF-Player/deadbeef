# Windows: one icon next to the executable
if is_windows
    install_data('32x32/deadbeef.png', install_dir: get_option('prefix'))
    subdir_done()
endif

# icons/<size>/deadbeef.* go into the hicolor theme. The two largest sizes are not installed.
foreach file : run_command(glob_cmd, meson.current_source_dir(), '*/deadbeef.*',
        '--exclude=512x512/', '--exclude=1024x1024/', check: true).stdout().split()
    install_data(file,
        install_dir: ddb_datadir / 'icons/hicolor' / fs.parent(file) / 'apps',
        install_mode: 'rw-r--r--')
endforeach
