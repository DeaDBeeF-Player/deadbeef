# The player. Not for Linux: Apple/ (Accelerate FFT) and ConvertUTF/ (junklib.c uses iconv here); the Objective-C
# cocoautil.m is for macOS.

deadbeef_sources = files(run_command(glob_cmd, meson.current_source_dir(), '**/*.c', '../external/wcwidth/*.c',
    '--exclude', 'Apple/', '--exclude', 'ConvertUTF/', check: true).stdout().splitlines())

executable('deadbeef', deadbeef_sources,
    # the root of the source folder: sources include "shared/..." and "external/..."
    include_directories: include_directories('..'),
    dependencies: [shared_dep, deps['dl'], deps['m'], deps['threads'], deps['dispatch'], deps['iconv'], deps['intl']],
    c_args: core_c_args,
    override_options: ['c_std=c99'],
    install: true)
