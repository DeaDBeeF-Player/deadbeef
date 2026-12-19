if not build['dumb']
    subdir_done()
endif

dumb_inc = [include_directories('dumb-kode54/include'), ddb_inc]
dumb_c_args = []
if cc.has_header('alloca.h')
    dumb_c_args += '-DHAVE_ALLOCA_H'
endif

# The SSE2 resampler is the only file compiled with -msse2
dumb_libs = []
if is_x86 and cc.has_argument('-msse2')
    dumb_libs += static_library('dumbsse2',
        files('dumb-kode54/src/helpers/resampler_sse2.c'),
        c_args: '-msse2',
        include_directories: dumb_inc,
        override_options: ['c_std=gnu99'],
        pic: true)
endif

# Not built: dumb-kode54/src/sigtypes and src/tools
shared_library('ddb_dumb',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '*.cpp', 'dumb-kode54/src/core/*.c',
        'dumb-kode54/src/helpers/*.c', 'dumb-kode54/src/it/*.c',
        '--exclude', 'dumb-kode54/src/helpers/resampler_sse2.c', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: dumb_inc,
    c_args: dumb_c_args,
    # autotools used CFLAGS for C++ too: no -std
    cpp_args: dumb_c_args + ['-fno-exceptions', '-fno-rtti', '-fno-unwind-tables'],
    link_with: dumb_libs,
    dependencies: [plugin_export['ddb_dumb'], plugin_cpp_dep, deps['m']],
    override_options: ['c_std=gnu99'])
