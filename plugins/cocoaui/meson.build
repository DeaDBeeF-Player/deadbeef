# Linux and Windows builds of the CocoaUI plugin on top of the ApeKitten AppKit/Foundation implementation
# (external/ApeKitten, see external/meson.build). macOS builds the plugin with Xcode.

if cocoaui_versions.length() == 0 and not build['cocoaui-windows']
    subdir_done()
endif

# Selectors of different shared objects (this plugin, libapekitten) are different pointers, so "action == @selector(x)"
# never matches here: sel_isEqual is required. The test (meson test, suite cocoaui) fails when a source of the plugin
# compares selectors with == or != (a line which is fine gets "// check-selector-compare: ok"); ci_scripts/windows_build.sh
# runs the same script.
test('cocoaui selector comparisons', find_program('sh'),
    args: [files('../../external/ApeKitten/scripts/check-selector-compare.sh'), meson.current_source_dir()],
    suite: 'cocoaui')

# Every folder of this one and of shared/ which has headers, and the folders above it
cocoaui_inc_dirs = []
foreach base : ['.', '../../shared']
    cocoaui_inc_dirs += base
    foreach header : run_command(glob_cmd, meson.current_source_dir() / base, '**/*.h', '--exclude=windows/',
            check: true).stdout().split()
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

# (Platform/ has a folder for each platform, ported/ is for Linux and Windows; Xcode builds apple/)
cocoaui_sources = files(run_command(glob_cmd, meson.current_source_dir(), '**/*.c', '**/*.m',
    '--exclude=Platform/apple/', is_windows ? '--exclude=Platform/linux/' : '--exclude=Platform/windows/',
    check: true).stdout().split())
cocoaui_sources += files('../../src/utf8.c')

# The prefix header is passed as "-include<file>" (joined, clang accepts both forms) on purpose: static builds use
# external/apbuild/apgcc as the compiler, which doesn't know that "-include" takes an argument and would take a
# separate "<file>" for a source file.
cocoaui_prefix = '-include' + meson.current_source_dir() / 'deadbeef-Prefix.pch'

# Two plugins, one per GTK version. Both can be built in one tree; a process can load only one of them, because GTK3 and
# GTK4 cannot live together. GUI plugins are found by the core by the "ddb_gui_<Name>" file name, with the
# "<file name without .so>_load" entry point, which main.m names with the COCOAUI_PLUGIN_LOAD macro.
# libapekitten is installed one folder above the plugins ($libdir, the plugins are in $libdir/deadbeef): the installed
# plugin finds it there with a relative rpath, from any prefix (and not only where the system looks, as from /usr).
# install_rpath comes first; in static builds that folder has the shipped libraries, which are to be found first anyway.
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
        dependencies: [plugin_export[name], apekitten_deps[ver], shared_dep, tinytext_dep,
            deps['cocoaui_gtk' + ver], deps['jansson'], deps['dispatch'], deps['curl'], deps['zlib'], deps['threads'], deps['m']],
        link_args: cocoaui_link_args,
        install_rpath: '$ORIGIN/..')
endforeach

# On Windows: one plugin, on libapekitten.dll. The core finds it by the same "ddb_gui_" prefix, and makes the process DPI
# aware for GUI plugins whose names start with "cocoaui" (src/plugins.c).
if build['cocoaui-windows']
    name = 'ddb_gui_cocoaui_windows'
    args = ['-fblocks', '-fvisibility=hidden']
    # The compatibility layer of the player (UTF-8 paths in stat, rename and so on), which shared/windows adds to the C
    # files only
    layer_args = ['-include' + meson.project_source_root() / 'shared/windows/mingw32_layer.h',
        '-I' + meson.project_source_root() / 'shared/windows/include']

    shared_library(name,
        cocoaui_sources,
        kwargs: plugin_kwargs,
        include_directories: cocoaui_inc,
        c_args: args,
        objc_args: args + layer_args + ['-DUNICODE', '-D_UNICODE', '-fobjc-runtime=gnustep-2.0', '-fobjc-arc',
            '-fno-exceptions', '-fno-objc-exceptions', '-DCOCOAUI_PLUGIN_LOAD=' + name + '_load', cocoaui_prefix],
        dependencies: [plugin_export[name], apekitten_deps['windows'], shared_dep, tinytext_dep, deps['jansson'],
            deps['dispatch'], deps['zlib'], deps['threads'], deps['m']],
        # Release builds drop unused sections (shared/windows), which would take the lists of Objective-C classes,
        # selectors and categories with them: nothing refers to those
        link_args: '-Wl,--no-gc-sections',
        link_language: 'c')
endif

# The PDFs of images/ (templates for the macOS asset catalog) are installed as they are: +[NSImage imageNamed:] finds
# "name.pdf" in the pixmaps directory and draws it from its vectors at run time (ApeKitten/PDF).
install_data(
    files(run_command(glob_cmd, meson.current_source_dir(), 'images/*.pdf', check: true).stdout().split()),
    install_dir: ddb_pixmapdir)

# The texts of the Help menu and the built-in UI layouts, which the app bundle holds on macOS: found through NSBundle
# resources, so the plugin adds this directory to the resource search path
# (on Windows everything is next to the executable, see the root meson.build)
cocoaui_resdir = is_windows ? 'cocoaui' : ddb_pkgdatadir / 'cocoaui'
install_data(
    files('help-cocoa.txt', '../../osx/Credits.rtf', '../../ChangeLog', '../../COPYING.GPLv2',
        '../../COPYING.LGPLv2.1'),
    install_dir: cocoaui_resdir)
install_subdir('DesignMode/UILayouts', install_dir: cocoaui_resdir)
