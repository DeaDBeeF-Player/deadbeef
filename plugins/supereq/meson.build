if not build['supereq']
    subdir_done()
endif

supereq_args = ['-DUSE_OOURA']

shared_library('supereq',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'libsupereq/*.c', 'libsupereq/*.cpp',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('libsupereq'), ddb_inc],
    c_args: supereq_args,
    cpp_args: supereq_args + ['-fno-exceptions', '-fno-rtti', '-fno-unwind-tables'],
    dependencies: [plugin_export['supereq'], plugin_cpp_dep, deps['m']],
    override_options: ['c_std=c99'])
