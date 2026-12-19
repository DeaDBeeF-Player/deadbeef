# Linux build of the CocoaUI plugin on top of the ApeKitten AppKit/Foundation implementation (external/ApeKitten,
# see external/meson.build). macOS builds the plugin with Xcode.

if cocoaui_versions.length() == 0
    subdir_done()
endif

# Every folder of this one and of shared/ which has headers, and the folders above it
cocoaui_inc_dirs = []
foreach base : ['.', '../../shared']
    cocoaui_inc_dirs += base
    foreach header : run_command(glob_cmd, meson.current_source_dir() / base, '**/*.h', '--exclude', 'windows/',
            check: true).stdout().splitlines()
        parts = header.split('/')
        dir = base
        foreach i : range(parts.length() - 1)
            dir = dir / parts[i]
            if dir not in cocoaui_inc_dirs
                cocoaui_inc_dirs += dir
            endif
        endforeach
    endforeach
endforeach
cocoaui_inc = include_directories(cocoaui_inc_dirs, '../../src', '../artwork', '../medialib', '../rg_scanner')

cocoaui_sources = files(run_command(glob_cmd, meson.current_source_dir(), '**/*.c', '**/*.m',
    check: true).stdout().splitlines())
cocoaui_sources += files('../../src/utf8.c')

# The prefix header is passed as "-include<file>" (joined, clang accepts both forms) on purpose: static builds use
# external/apbuild/apgcc as the compiler, which doesn't know that "-include" takes an argument and would take a
# separate "<file>" for a source file.
cocoaui_prefix = '-include' + meson.current_source_dir() / 'deadbeef-Prefix.pch'

# Two plugins, one per GTK version. Both can be built in one tree; a process can load only one of them, because GTK3 and
# GTK4 cannot live together. GUI plugins are found by the core by the "ddb_gui_<Name>" file name, with the
# "<file name without .so>_load" entry point, which main.m names with the COCOAUI_PLUGIN_LOAD macro.
foreach ver : cocoaui_versions
    name = 'ddb_gui_cocoaui_GTK' + ver
    args = ['-DCR_GTK=' + ver, '-fblocks', '-fvisibility=hidden']

    shared_library(name,
        cocoaui_sources,
        kwargs: plugin_kwargs,
        include_directories: cocoaui_inc,
        c_args: args,
        objc_args: args + ['-fobjc-runtime=gnustep-2.0', '-fobjc-arc',
            '-DCOCOAUI_PLUGIN_LOAD=' + name + '_load', cocoaui_prefix],
        dependencies: [plugin_export[name], apekitten_deps[ver], shared_dep, deps['cocoaui_gtk' + ver],
            deps['jansson'], deps['dispatch'], deps['curl'], deps['zlib'], deps['threads'], deps['m']],
        # see meson/deps
        link_args: '-L' + cocoaui_dispatch_libdir,
        install_rpath: cocoaui_dispatch_libdir)
endforeach

# The PDFs of images/ (templates for the macOS asset catalog) are installed as they are: +[NSImage imageNamed:] finds
# "name.pdf" in the pixmaps directory and draws it from its vectors at run time (ApeKitten/PDF).
install_data(
    files(run_command(glob_cmd, meson.current_source_dir(), 'images/*.pdf', check: true).stdout().splitlines()),
    install_dir: ddb_pixmapdir)

# The texts of the Help menu and the built-in UI layouts, which the app bundle holds on macOS: found through NSBundle
# resources, so the plugin adds this directory to the resource search path
cocoaui_resdir = ddb_pkgdatadir / 'cocoaui'
install_data(
    files('help-cocoa.txt', '../../osx/Credits.rtf', '../../ChangeLog', '../../COPYING.GPLv2',
        '../../COPYING.LGPLv2.1'),
    install_dir: cocoaui_resdir)
install_subdir('DesignMode/UILayouts', install_dir: cocoaui_resdir)
