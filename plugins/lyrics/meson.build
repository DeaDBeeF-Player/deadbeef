if not build['lyrics']
    subdir_done()
endif

# lyrics_gtk2 and lyrics_gtk3
foreach ver : gtk_versions
    name = 'lyrics_gtk' + ver
    # support.c is only for the GTK2 version
    exclude = ver == '3' ? ['--exclude=support.c'] : []
    shared_library(name,
        files(run_command(glob_cmd, meson.current_source_dir(), '*.c', exclude,
            check: true).stdout().split()),
        kwargs: plugin_kwargs,
        include_directories: ddb_inc,
        dependencies: [plugin_export[name], tinytext_dep, deps['gtk' + ver]],
        override_options: ['c_std=c99'],
        install_rpath: tinytext_plugin_rpath)
endforeach
