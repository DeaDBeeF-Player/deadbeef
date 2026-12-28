# Bundled external libraries which are built from here (mp4p is a submodule, so its build is not inside it)

mp4p_inc = include_directories('mp4p/include')

mp4p_lib = static_library('mp4p',
    files(run_command(glob_cmd, meson.current_source_dir(), 'mp4p/src/*.c', check: true).stdout().split()),
    include_directories: [mp4p_inc, ddb_inc],
    override_options: ['c_std=c99'],
    pic: true)

mp4p_dep = declare_dependency(link_with: mp4p_lib, include_directories: mp4p_inc)

# tinytext translates the texts (shared/localization.h). It is a dynamic library, since the player and the plugins must
# share one copy with the loaded translations. A target with translated texts has tinytext_dep in its dependencies, and
# tinytext_exe_rpath or tinytext_plugin_rpath as its install_rpath, to find the library in $libdir from any prefix.
# Without localization the dependency is empty, and the submodule is not needed.
tinytext_dep = declare_dependency()
tinytext_exe_rpath = ''
tinytext_plugin_rpath = ''
if nls
    if not fs.is_file('tinytext/src/tinytext.h')
        error('The submodule external/tinytext is missing: run "git submodule update --init", or build with -Dnls=false.')
    endif

    # On Windows undo the project-wide flags of shared/windows (the compatibility layer of the player, which renames
    # library functions)
    tinytext_args = is_windows ? ['-U_POSIX_C_SOURCE', '-D_MINGW32_LAYER_H_', '-fbuiltin'] : []

    tinytext_lib = shared_library('tinytext',
        files(run_command(glob_cmd, meson.current_source_dir(), 'tinytext/src/*.c', check: true).stdout().split()),
        c_args: tinytext_args + ['-DTINYTEXT_BUILD'],
        override_options: ['c_std=c99'],
        install: true,
        install_dir: is_windows ? ddb_bindir : ddb_libdir)
    tinytext_dep = declare_dependency(link_with: tinytext_lib)

    if not is_windows
        tinytext_plugin_rpath = '$ORIGIN/..'
        if not fs.is_absolute(ddb_bindir) and not fs.is_absolute(ddb_libdir)
            tinytext_exe_rpath = '$ORIGIN'
            foreach part : ddb_bindir.split('/')
                tinytext_exe_rpath = tinytext_exe_rpath / '..'
            endforeach
            tinytext_exe_rpath = tinytext_exe_rpath / ddb_libdir
        endif
    endif
endif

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
# the sources. On Windows there is one library on top of Win32, libapekitten.dll, in apekitten_deps['windows'].
apekitten_deps = {}
# The list_files.py arguments of each library's sources (checked at the end)
apekitten_source_globs = {}

# The translations of ApeKitten's own texts are compiled into each library, together with a copy of tinytext with hidden
# symbols. It is DeaDBeeF's external/tinytext: the submodule of the same name inside ApeKitten is only for its Makefiles.
apekitten_localization = declare_dependency()
if nls and (build['cocoaui-windows'] or cocoaui_versions.length() > 0)
    apekitten_translations = custom_target('apekitten-translations',
        input: files(run_command(glob_cmd, meson.current_source_dir(), 'ApeKitten/po/*.po',
            check: true).stdout().split()),
        output: 'apekitten_translations.c',
        command: [python3, files('tinytext/tools/tinytext_table.py'), '--msgfmt', find_program('msgfmt'),
            '--name', '_CRTranslations', '-o', '@OUTPUT@', '@INPUT@'],
        depend_files: files('tinytext/tools/tinytext_table.py'))
    # (sources, not a static library: the link of the static build does not find the symbols of one)
    apekitten_localization = declare_dependency(
        sources: [files(run_command(glob_cmd, meson.current_source_dir(), 'tinytext/src/*.c',
            check: true).stdout().split()), apekitten_translations],
        compile_args: ['-DCR_LOCALIZATION=1', '-DTINYTEXT_STATIC'],
        include_directories: include_directories('tinytext/src'))
endif

if build['cocoaui-windows']
    # What external/ApeKitten/Makefile.windows builds into its DLL
    glob_args = [meson.current_source_dir(),
        '--add=ApeKitten/runtime/objc_runtime.c',
        '--add=ApeKitten/runtime/objc_pin_win32.c',
        '--add=ApeKitten/runtime/objc_msgSend_x86_64.S',
        '--add=ApeKitten/runtime/dispatch_win32_bridge.c',
        'ApeKitten/ApeKitten/**/*.c',
        'ApeKitten/ApeKitten/**/*.m',
        'ApeKitten/ApeKitten/AppKit/win32/*.cpp',
        '--exclude=ApeKitten/ApeKitten/AppKit/gtk*/',
        '--exclude=ApeKitten/ApeKitten/Foundation/posix/']
    apekitten_source_globs += {'windows': glob_args}
    sources = files(run_command(glob_cmd, glob_args, check: true).stdout().split())
    # the manifest of the DLL: common controls 6 (CRActCtx.m)
    sources += import('windows').compile_resources('ApeKitten/ApeKitten/AppKit/win32/app_dll.rc',
        depend_files: files('ApeKitten/ApeKitten/AppKit/win32/app.manifest'),
        include_directories: include_directories('ApeKitten/ApeKitten/AppKit/win32'))

    apekitten_inc = include_directories('ApeKitten/runtime', 'ApeKitten/ApeKitten', 'ApeKitten/runtime/win32/include')

    # Of the libraries below these two are no import libraries: the thousands of constants of the Windows SDK in them
    # would be exported too
    static_libs = []
    foreach name : ['libuuid.a', 'libgdiplus.a']
        static_libs += files(run_command(cc.cmd_array(), '-print-file-name=' + name, check: true).stdout().strip())
    endforeach
    excluded_symbols = custom_target('apekitten-excluded-symbols',
        input: static_libs,
        output: 'apekitten-excluded-symbols.rsp',
        command: [find_program('ApeKitten/scripts/windows-excluded-symbols.sh'), find_program('x86_64-w64-mingw32-nm'),
            '@OUTPUT@', '@INPUT@'])

    # Undo the project-wide flags of shared/windows (the compatibility layer of the player, which renames stat, rename
    # and others), and keep unused functions: a program may use every one of them
    win_args = ['-U_POSIX_C_SOURCE', '-D_MINGW32_LAYER_H_', '-fbuiltin', '-fno-function-sections',
        '-fno-data-sections', '-DUNICODE', '-D_UNICODE']

    apekitten_lib = shared_library('apekitten',
        sources,
        include_directories: apekitten_inc,
        c_args: win_args,
        # (a COM class can refer to __cxa_pure_virtual at -O0: ApeKitten's CRCxxRuntime.c has it)
        cpp_args: win_args + ['-fno-exceptions', '-fno-rtti', '-fno-threadsafe-statics'],
        objc_args: ['-DUNICODE', '-D_UNICODE', '-fobjc-runtime=gnustep-2.0', '-fobjc-arc', '-fblocks',
            '-fno-exceptions', '-fno-objc-exceptions'],
        dependencies: [apekitten_localization, deps['dispatch'], deps['zlib'], deps['threads']],
        link_args: [
            '-lwinhttp', '-lshell32', '-lole32', '-luuid', '-lgdiplus', '-lgdi32', '-ldwmapi', '-ladvapi32',
            '-lcomctl32', '-luxtheme', '-lcomdlg32', '-lshcore', '-limm32', '-luser32',
            # Drops the unused constants of the SDK. Only COMDAT sections can go, and the lists of the classes and
            # categories are in others; what registers them has to be named, or no class would exist at run time.
            '-Wl,--gc-sections', '-Wl,--icf=none', '-Wl,-Xlink=-include:.objc_ctor',
            # every symbol of its own is exported; the class of constant strings also has to be exported by name, as data
            '-Wl,--export-all-symbols', '-Wl,@' + excluded_symbols.full_path(),
            '-Xlinker', '-Xlink=-export:$_OBJC_CLASS_NSConstantString,data',
            # clang refers to that class as if it came from a DLL, lld resolves it
            '-Wl,-Xlink=-ignore:4217',
        ],
        link_depends: excluded_symbols,
        # the C++ files offer a C interface and need nothing of a C++ library
        link_language: 'c',
        override_options: ['cpp_std=c++14'],
        install: true,
        install_dir: ddb_bindir)

    # Fails the build when a class, function or constant of the public headers isn't exported, or one of the SDK is
    custom_target('apekitten-exports-check',
        input: apekitten_lib,
        output: 'apekitten-exports.stamp',
        command: [python3, files('ApeKitten/scripts/check-windows-exports.py'), '--stamp', '@OUTPUT@',
            '--readobj', find_program('llvm-readobj'), '--excluded', excluded_symbols,
            '--root', meson.current_source_dir() / 'ApeKitten', '@INPUT@', '--', cc.cmd_array(), get_option('objc_args'),
            '-I' + meson.current_source_dir() / 'ApeKitten/runtime',
            '-I' + meson.current_source_dir() / 'ApeKitten/ApeKitten',
            '-I' + meson.current_source_dir() / 'ApeKitten/runtime/win32/include',
            '-DUNICODE', '-D_UNICODE', '-fobjc-runtime=gnustep-2.0', '-fobjc-arc', '-fblocks'],
        build_by_default: true)

    apekitten_deps += {'windows': declare_dependency(link_with: apekitten_lib, include_directories: apekitten_inc,
        link_args: ['-lgdi32', '-luser32', '-Wl,-Xlink=-ignore:4217'])}
endif

foreach ver : cocoaui_versions
    other = ver == '3' ? '4' : '3'
    # swift_interop.c is for Swift programs only. objc_msgSend is in assembly, one file per architecture. The win32
    # folders and dispatch_win32_bridge.c are the Windows backend.
    glob_args = [meson.current_source_dir(),
        'ApeKitten/runtime/*.c',
        '--add=ApeKitten/runtime/objc_msgSend_' + cpu + '.S',
        'ApeKitten/ApeKitten/**/*.c',
        'ApeKitten/ApeKitten/**/*.m',
        '--exclude=ApeKitten/runtime/swift_interop.c',
        '--exclude=ApeKitten/ApeKitten/AppKit/gtk' + other + '/',
        '--exclude=ApeKitten/ApeKitten/*/win32/',
        '--exclude=ApeKitten/runtime/dispatch_win32_bridge.c']
    apekitten_source_globs += {'gtk' + ver: glob_args}
    sources = files(run_command(glob_cmd, glob_args, check: true).stdout().split())
    apekitten_inc = include_directories('ApeKitten/runtime', 'ApeKitten/ApeKitten')
    gtk_args = ['-DCR_GTK=' + ver]

    apekitten_lib = shared_library('apekitten-gtk' + ver,
        sources,
        include_directories: apekitten_inc,
        c_args: gtk_args,
        objc_args: gtk_args + ['-fobjc-runtime=gnustep-2.0', '-fobjc-arc', '-fblocks'],
        dependencies: [deps['cocoaui_gtk' + ver], deps['dispatch'], deps['curl'], deps['zlib'], deps['threads'],
            deps['m'], apekitten_localization],
        # A static zlib must not be exported: the libpng of the system would use it, and crash if the library can't be
        # loaded because GTK is too old, when the player falls back to GTKUI
        link_args: cocoaui_link_args + ['-Wl,--exclude-libs,libz.a'],
        install: true,
        install_dir: ddb_libdir)
    test('apekitten-gtk' + ver + ' does not export zlib', python3,
        args: [files('../meson/check_exports.py'), find_program('nm'), apekitten_lib, 'inflateInit2_', 'deflateInit_',
            'crc32'],
        suite: 'cocoaui')

    apekitten_deps += {ver: declare_dependency(link_with: apekitten_lib, include_directories: apekitten_inc)}
endforeach

# Meson lists the sources of ApeKitten when it configures, and does not see a file which is added to ApeKitten or
# removed later (a new ApeKitten version). The default build compares each list with the files there are now
# (list_files.py --check; ninja runs it again only when one of the searched folders changes) and fails with what to do
# when they differ.
foreach name, glob_args : apekitten_source_globs
    list_name = 'apekitten-@0@-sources'.format(name)
    configured = configure_file(output: list_name + '.txt', command: [glob_cmd, glob_args, '--write=@OUTPUT@'])
    custom_target(list_name + '-check',
        output: list_name + '.stamp',
        command: [glob_cmd, glob_args, '--check=' + (meson.current_build_dir() / list_name + '.txt'),
            '--stamp=@OUTPUT@', '--depfile=@DEPFILE@'],
        depfile: list_name + '.d',
        depend_files: configured,
        build_by_default: true)
endforeach
