# The player. Not for Linux: Apple/ (Accelerate FFT) and ConvertUTF/ (junklib.c uses iconv here); the Objective-C
# cocoautil.m is for macOS.

deadbeef_sources = files(run_command(glob_cmd, meson.current_source_dir(), '**/*.c', '../external/wcwidth/*.c',
    '--exclude=Apple/', '--exclude=ConvertUTF/', check: true).stdout().split())

exe_kwargs = {}
if is_windows
    windows = import('windows')
    # The icon of the executable (Explorer, task bar, Alt+Tab, the windows of the UIs): an .ico with the PNG icons of
    # the other platforms, made at build time. The resource script finds it in the build folder.
    ico_sizes = ['16x16', '24x24', '32x32', '48x48', '64x64', '128x128', '256x256']
    ico_pngs = []
    foreach size : ico_sizes
        ico_pngs += files('../icons' / size / 'deadbeef.png')
    endforeach
    deadbeef_ico = custom_target('deadbeef.ico',
        input: ico_pngs,
        output: 'deadbeef.ico',
        command: [python3, files('../icons/make_ico.py'), '@OUTPUT@', '@INPUT@'])
    deadbeef_sources += windows.compile_resources('../icons/deadbeef-icon.rc', '../shared/windows/Resources.rc',
        args: ['--define', 'VERSION="@0@"'.format(meson.project_version())],
        depends: deadbeef_ico,
        include_directories: include_directories('.'))
    # debug builds have a console, for the log
    exe_kwargs = {'win_subsystem': get_option('debug') ? 'console' : 'windows', 'install_dir': ddb_bindir}
endif

executable('deadbeef', deadbeef_sources,
    kwargs: exe_kwargs,
    # the root of the source folder: sources include "shared/..." and "external/..."
    include_directories: include_directories('..'),
    dependencies: [shared_dep, tinytext_dep, deps['dl'], deps['m'], deps['threads'], deps['dispatch'], deps['iconv'],
        platform_dep],
    c_args: core_c_args,
    override_options: ['c_std=c99'],
    install: true,
    install_rpath: tinytext_exe_rpath)
