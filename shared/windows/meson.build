# The Windows compatibility layer: flags for all targets, and platform_dep for every binary.

add_project_arguments(
    '-include', meson.current_source_dir() / 'mingw32_layer.h',
    '-I' + meson.current_source_dir() / 'include',
    '-fno-builtin',
    '-DUSE_STDIO',
    '-D_POSIX_C_SOURCE',
    language: ['c', 'cpp'])

if get_option('debug')
    add_project_arguments('-DDEBUG', language: ['c', 'cpp'])
else
    # drop unused code and data
    add_project_arguments('-ffunction-sections', '-fdata-sections', language: ['c', 'cpp'])
    add_project_link_arguments('-Wl,--gc-sections', language: ['c', 'cpp'])
endif

# mkstemp.c and mmap.c are not used
libwin = static_library('win',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '--exclude=mkstemp.c', '--exclude=mmap.c',
        check: true).stdout().split()),
    include_directories: include_directories('../../include'),
    dependencies: deps['dl'])

platform_dep = declare_dependency(
    link_with: libwin,
    link_args: ['-lws2_32', '-lpsapi', '-lshlwapi'],
    dependencies: [deps['dl'], deps['iconv'], deps['intl']])
