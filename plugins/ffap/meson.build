if not build['ffap']
    subdir_done()
endif

# ffap_apple_intrin.c is for macOS. asm.S and int_neon.S are not used, x86inc.asm is %included.
ffap_sources = files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '--exclude', 'ffap_apple_intrin.c',
    check: true).stdout().splitlines())

ffap_nasm_args = []
if is_x86
    ffap_sources += files('dsputil_nasm.asm')
    ffap_nasm_args = ['-D', cpu == 'x86_64' ? 'ARCH_X86_64' : 'ARCH_X86_32', '-DPIC']
elif cpu == 'aarch64'
    ffap_sources += files('ffap_dsp_aarch64.S')
endif

shared_library('ffap',
    ffap_sources,
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    nasm_args: ffap_nasm_args,
    dependencies: [plugin_export['ffap'], deps['m']],
    override_options: ['c_std=c99'])
