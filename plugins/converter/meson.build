if not build['converter']
    subdir_done()
endif

# The user interface is in the GUI plugins
shared_library('converter',
    files('converter.c'),
    kwargs: plugin_kwargs,
    c_args: ['-DUSE_TAGGING=1'],
    dependencies: [plugin_export['converter'], shared_dep],
    override_options: ['c_std=c99'])

# The presets of all platforms, and those whose commands exist only here. convpresets_macos is used by the Xcode project.
install_subdir('convpresets', install_dir: ddb_plugindir)
install_subdir(is_windows ? 'convpresets_windows' : 'convpresets_posix',
    install_dir: ddb_plugindir / 'convpresets',
    strip_directory: true)
install_headers('converter.h', install_dir: ddb_sdkdir)
