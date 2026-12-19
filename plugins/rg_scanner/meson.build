if not build['rgscanner']
    subdir_done()
endif

rg_scanner_args = []
if is_x86 and cc.has_argument('-msse2')
    rg_scanner_args += ['-msse2', '-mfpmath=sse']
endif

shared_library('rg_scanner',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', 'ebur128/*.c',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    c_args: rg_scanner_args,
    dependencies: [plugin_export['rg_scanner'], deps['dispatch'], deps['m']],
    override_options: ['c_std=c99'])
