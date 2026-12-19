install_headers('gtkui_api.h', install_dir: ddb_sdkdir)

if not have_gtk
    subdir_done()
endif

# ddb_gui_GTK2 and ddb_gui_GTK3
foreach ver : gtk_versions
    name = 'ddb_gui_GTK' + ver

    # gtkui-gresources.c is generated here, but an in-tree autotools build leaves one in the source folder too
    exclude = ['--exclude', 'gtkui-gresources.c']
    if ver == '2'
        exclude += ['--exclude', 'deadbeefapp.c'] # GtkApplication
    endif
    sources = files(run_command(glob_cmd, meson.current_source_dir(), '**/*.c', exclude,
        check: true).stdout().splitlines())
    sources += files('../../src/utf8.c')

    if ver == '3'
        gnome = import('gnome')
        sources += gnome.compile_resources('gtkui-gresources', 'gtkui.gresources.xml')
    endif

    shared_library(name,
        sources,
        kwargs: plugin_kwargs,
        c_args: ['-Werror', '-DGLIB_DISABLE_DEPRECATION_WARNINGS', '-DGDK_DISABLE_DEPRECATION_WARNINGS',
            '-DGTK_DISABLE_DEPRECATION_WARNINGS'],
        dependencies: [plugin_export[name], shared_dep, deps['gtk' + ver], deps['m'], deps['jansson'],
            deps['dispatch']],
        override_options: ['c_std=c99'])
endforeach

install_subdir('ui_layouts', install_dir: ddb_plugindir)
