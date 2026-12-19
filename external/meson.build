# Bundled external libraries which are built from here (mp4p is a submodule, so its build is not inside it)

mp4p_inc = include_directories('mp4p/include')

mp4p_lib = static_library('mp4p',
    files(run_command(glob_cmd, meson.current_source_dir(), 'mp4p/src/*.c', check: true).stdout().splitlines()),
    include_directories: [mp4p_inc, ddb_inc],
    override_options: ['c_std=c99'],
    pic: true)

mp4p_dep = declare_dependency(link_with: mp4p_lib, include_directories: mp4p_inc)

# ApeKitten (Objective-C runtime, Foundation and AppKit on top of GTK3 or GTK4), used by the CocoaUI plugins: a dynamic
# library per GTK version, libapekitten-gtk<version>.so, in apekitten_deps['<version>']. The submodule's Makefile is not
# used. The two libraries differ in the files of AppKit/gtk3 or AppKit/gtk4, and -DCR_GTK selects the backend inside
# the sources.
apekitten_deps = {}
foreach ver : cocoaui_versions
    other = ver == '3' ? '4' : '3'
    # swift_interop.c is for Swift programs only. objc_msgSend is in assembly, one file per architecture.
    sources = files(run_command(glob_cmd, meson.current_source_dir(),
        'ApeKitten/runtime/*.c',
        'ApeKitten/runtime/objc_msgSend_' + cpu + '.S',
        'ApeKitten/ApeKitten/**/*.c',
        'ApeKitten/ApeKitten/**/*.m',
        '--exclude', 'ApeKitten/runtime/swift_interop.c',
        '--exclude', 'ApeKitten/ApeKitten/AppKit/gtk' + other + '/',
        check: true).stdout().splitlines())
    apekitten_inc = include_directories('ApeKitten/runtime', 'ApeKitten/ApeKitten')
    gtk_args = ['-DCR_GTK=' + ver]

    apekitten_lib = shared_library('apekitten-gtk' + ver,
        sources,
        include_directories: apekitten_inc,
        c_args: gtk_args,
        objc_args: gtk_args + ['-fobjc-runtime=gnustep-2.0', '-fobjc-arc', '-fblocks'],
        dependencies: [deps['cocoaui_gtk' + ver], deps['dispatch'], deps['curl'], deps['zlib'], deps['threads'],
            deps['m']],
        # libdispatch (and the BlocksRuntime which comes with it), where distributions don't have it. -L takes that
        # BlocksRuntime rather than one of the distribution.
        link_args: '-L/usr/local/lib',
        install_rpath: '/usr/local/lib',
        install: true,
        install_dir: ddb_libdir)

    apekitten_deps += {ver: declare_dependency(link_with: apekitten_lib, include_directories: apekitten_inc)}
endforeach
