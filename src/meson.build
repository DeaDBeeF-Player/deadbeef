# The player. Not for Linux: Apple/ (Accelerate FFT) and ConvertUTF/ (junklib.c uses iconv here); the Objective-C
# cocoautil.m is for macOS.

deadbeef_sources = files(run_command(glob_cmd, meson.current_source_dir(), '**/*.c', '../external/wcwidth/*.c',
    '--exclude=Apple/', '--exclude=ConvertUTF/', check: true).stdout().split())

exe_kwargs = {}
if is_windows
    windows = import('windows')
    deadbeef_sources += windows.compile_resources('../icons/deadbeef-icon.rc', '../shared/windows/Resources.rc',
        args: ['--define', 'VERSION="@0@"'.format(meson.project_version())],
        include_directories: include_directories('../icons'))
    # debug builds have a console, for the log
    exe_kwargs = {'win_subsystem': get_option('debug') ? 'console' : 'windows', 'install_dir': ddb_bindir}
endif

executable('deadbeef', deadbeef_sources,
    kwargs: exe_kwargs,
    # the root of the source folder: sources include "shared/..." and "external/..."
    include_directories: include_directories('..'),
    dependencies: [shared_dep, deps['dl'], deps['m'], deps['threads'], deps['dispatch'], deps['iconv'], deps['intl'], platform_dep],
    c_args: core_c_args,
    override_options: ['c_std=c99'],
    install: true)
