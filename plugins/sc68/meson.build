if not build['sc68']
    subdir_done()
endif

# Excluded: files which are #included by others (also emu68/lines/), the winui dialogs, the command line tools
# (sc68/sc68.c, unice68/unice68.c) and emu68/cc68.c, crc32.c
sc68_sources = files(run_command(glob_cmd, meson.current_source_dir(), '*.c',
    'libsc68/desa68/*.c',
    'libsc68/file68/src/*.c',
    'libsc68/libsc68/*.c',
    'libsc68/libsc68/dial68/*.c',
    'libsc68/libsc68/emu68/*.c',
    'libsc68/libsc68/io68/*.c',
    'libsc68/unice68/*.c',
    '--exclude', 'libsc68/libsc68/emu68/cc68.c',
    '--exclude', 'libsc68/libsc68/emu68/crc32.c',
    '--exclude', 'libsc68/libsc68/emu68/line?_68.c',
    '--exclude', 'libsc68/libsc68/emu68/table68.c',
    '--exclude', 'libsc68/libsc68/io68/ym_atarist_table.c',
    '--exclude', 'libsc68/libsc68/io68/ym_linear_table.c',
    '--exclude', 'libsc68/unice68/unice68.c',
    check: true).stdout().splitlines())

sc68_args = [
    '-DSC68_SHARED_DATA_PATH="."',
    '-DHAVE_GETENV=1',
    '-DHAVE_CONFIG_CONFIG68_H=1',
    '-DHAVE_STRING_H=1',
    '-DHAVE_STDLIB_H=1',
    '-DHAVE_STDINT_H=1',
    '-DHAVE_ASSERT_H',
    '-DHAVE_LIMITS_H=1',
    '-DHAVE_SYS_TYPES_H=1',
    '-DHAVE_BASENAME=1',
    '-DEMU68_MONOLITIC=1',
    '-DPACKAGE_VERNUM=300',
    '-DEMU68_EXPORT',
    '-DNDEBUG=1',
    '-DNDEBUG_LIBSC68=1',
    '-DUSE_FILE68=1',
    '-DUSE_UNICE68=1',
    '-DHAVE_INTMAX_T',
    '-DHAVE_STDIO_H=1',
    '-DHAVE_MEMORY_H=1',
    '-DHAVE_MALLOC=1',
    '-DHAVE_FREE=1',
    '-DHAVE_LONG_LONG_INT=1',
    '-DHAVE_LONG_FILE_NAMES=1',
    '-DHAVE_LIBGEN_H=1',
    '-DHAVE_INTTYPES_H=1',
    '-DHAVE_DLFCN_H=1',
]

shared_library('in_sc68',
    sc68_sources,
    kwargs: plugin_kwargs,
    include_directories: [include_directories('libsc68/file68', 'libsc68/file68/sc68', 'libsc68/unice68',
        'libsc68/libsc68', 'libsc68/libsc68/sc68', 'libsc68/libsc68/emu68'), ddb_inc],
    c_args: sc68_args,
    dependencies: [plugin_export['in_sc68'], deps['zlib']],
    override_options: ['c_std=c99'])

# Replay routines of the 68000 players, loaded at run time. Only *.bin: the folder has other files too.
install_data(
    files(run_command(glob_cmd, meson.current_source_dir(), 'libsc68/file68/data68/Replay/*.bin',
        check: true).stdout().splitlines()),
    install_dir: ddb_plugindir / 'data68/Replay',
    install_mode: 'rw-r--r--')
