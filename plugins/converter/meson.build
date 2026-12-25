if not build['converter']
    subdir_done()
endif

# The other sources in this folder are of the GTK user interface, converter_gtk2 and converter_gtk3
shared_library('converter',
    files('converter.c'),
    kwargs: plugin_kwargs,
    c_args: ['-DUSE_TAGGING=1'],
    dependencies: [plugin_export['converter'], shared_dep],
    override_options: ['c_std=c99'])

# converter_gtk2 and converter_gtk3
foreach ver : gtk_versions
    name = 'converter_gtk' + ver
    # callbacks.c is empty Glade output, not compiled
    shared_library(name,
        files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '--exclude=converter.c',
            '--exclude=callbacks.c', check: true).stdout().split()),
        kwargs: plugin_kwargs,
        include_directories: ddb_inc,
        dependencies: [plugin_export[name], shared_dep, tinytext_dep, deps['gtk' + ver]],
        override_options: ['c_std=c99'],
        install_rpath: tinytext_plugin_rpath)
endforeach

# The presets of all platforms, and those whose commands exist only here. convpresets_macos is used by the Xcode project.
install_subdir('convpresets', install_dir: ddb_plugindir)
install_subdir(is_windows ? 'convpresets_windows' : 'convpresets_posix',
    install_dir: ddb_plugindir / 'convpresets',
    strip_directory: true)
install_headers('converter.h', install_dir: ddb_sdkdir)
