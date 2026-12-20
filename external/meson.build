# Bundled external libraries which are built from here (mp4p is a submodule, so its build is not inside it)

mp4p_inc = include_directories('mp4p/include')

mp4p_lib = static_library('mp4p',
    files(run_command(glob_cmd, meson.current_source_dir(), 'mp4p/src/*.c', check: true).stdout().split()),
    include_directories: [mp4p_inc, ddb_inc],
    override_options: ['c_std=c99'],
    pic: true)

mp4p_dep = declare_dependency(link_with: mp4p_lib, include_directories: mp4p_inc)

# The plugins in the ddb_output_pw and ddb_dsp_libretro submodules. Their own build files are not used (the meson.build
# of ddb_output_pw is a separate project).
if build['pipewire']
    # pw_time_print.c is not part of the plugin
    shared_library('ddb_out_pw',
        files(run_command(glob_cmd, meson.current_source_dir(), 'ddb_output_pw/*.c',
            '--exclude=ddb_output_pw/pw_time_print.c', check: true).stdout().split()),
        kwargs: plugin_kwargs,
        include_directories: ddb_inc,
        c_args: '-DPW_ENABLE_DEPRECATED',
        dependencies: [plugin_export['ddb_out_pw'], deps['pipewire']],
        override_options: ['c_std=c99'])
endif

if build['libretro']
    # No plugin_cpp_dep: static builds don't link this plugin to libstdc++
    shared_library('ddb_dsp_libretro',
        files(run_command(glob_cmd, meson.current_source_dir(), 'ddb_dsp_libretro/*.cpp',
            check: true).stdout().split()),
        kwargs: plugin_kwargs,
        include_directories: ddb_inc,
        cpp_args: is_x86 and cxx.has_argument('-msse3') ? ['-msse3'] : [],
        dependencies: plugin_export['ddb_dsp_libretro'],
        override_options: ['cpp_std=c++11'])
endif

# ApeKitten (Objective-C runtime, Foundation and AppKit on top of GTK3 or GTK4), used by the CocoaUI plugins: a dynamic
# library per GTK version, libapekitten-gtk<version>.so, in apekitten_deps['<version>']. The submodule's Makefile is not
# used. The two libraries differ in the files of AppKit/gtk3 or AppKit/gtk4, and -DCR_GTK selects the backend inside
# the sources.
apekitten_deps = {}
foreach ver : cocoaui_versions
    other = ver == '3' ? '4' : '3'
    # swift_interop.c is for Swift programs only. objc_msgSend is in assembly, one file per architecture. The win32
    # folders and dispatch_win32_bridge.c are the Windows backend.
    sources = files(run_command(glob_cmd, meson.current_source_dir(),
        'ApeKitten/runtime/*.c',
        '--add=ApeKitten/runtime/objc_msgSend_' + cpu + '.S',
        'ApeKitten/ApeKitten/**/*.c',
        'ApeKitten/ApeKitten/**/*.m',
        '--exclude=ApeKitten/runtime/swift_interop.c',
        '--exclude=ApeKitten/ApeKitten/AppKit/gtk' + other + '/',
        '--exclude=ApeKitten/ApeKitten/*/win32/',
        '--exclude=ApeKitten/runtime/dispatch_win32_bridge.c',
        check: true).stdout().split())
    apekitten_inc = include_directories('ApeKitten/runtime', 'ApeKitten/ApeKitten')
    gtk_args = ['-DCR_GTK=' + ver]

    apekitten_lib = shared_library('apekitten-gtk' + ver,
        sources,
        include_directories: apekitten_inc,
        c_args: gtk_args,
        objc_args: gtk_args + ['-fobjc-runtime=gnustep-2.0', '-fobjc-arc', '-fblocks'],
        dependencies: [deps['cocoaui_gtk' + ver], deps['dispatch'], deps['curl'], deps['zlib'], deps['threads'],
            deps['m']],
        link_args: cocoaui_link_args,
        install: true,
        install_dir: ddb_libdir)

    apekitten_deps += {ver: declare_dependency(link_with: apekitten_lib, include_directories: apekitten_inc)}
endforeach
