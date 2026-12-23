if not build['shellexecui']
    subdir_done()
endif

# shellexecui_gtk2 and shellexecui_gtk3
foreach ver : gtk_versions
    name = 'shellexecui_gtk' + ver
    shared_library(name,
        files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
        kwargs: plugin_kwargs,
        include_directories: ddb_inc,
        dependencies: [plugin_export[name], tinytext_dep, deps['gtk' + ver]],
        override_options: ['c_std=c99'],
        install_rpath: tinytext_plugin_rpath)
endforeach
