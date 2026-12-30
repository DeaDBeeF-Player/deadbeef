if not build['ffap']
    subdir_done()
endif

# ffap_apple_intrin.c is for macOS. asm.S and int_neon.S are not used, x86inc.asm is %included.
ffap_sources = files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '--exclude=ffap_apple_intrin.c',
    check: true).stdout().split())
ffap_sources += files('../../shared/tagpriority.c')

if is_x86
    if is_windows
        nasm_format_args = ['-f', 'win64', '-DARCH_X86_64']
    else
        nasm_format_args = cpu == 'x86_64' ? ['-f', 'elf64', '-D__x86_64__', '-DARCH_X86_64', '-DELF'] \
            : ['-f', 'elf32', '-DARCH_X86_32', '-DELF']
        if get_option('debug')
            nasm_format_args += ['-g', '-F', 'dwarf']
        endif
    endif
    ffap_sources += custom_target('dsputil_nasm',
        input: 'dsputil_nasm.asm',
        output: 'dsputil_nasm.asm.o',
        depfile: 'dsputil_nasm.asm.d',
        # nasm needs the trailing slash of -I, to find x86inc.asm
        command: [nasm, nasm_format_args, '-DPIC','-Ox', '-I', meson.current_source_dir() + '/',
            '-MD', '@DEPFILE@', '-MQ', '@OUTPUT@', '-o', '@OUTPUT@', '@INPUT@'])
elif cpu == 'aarch64'
    ffap_sources += files('ffap_dsp_aarch64.S')
endif

shared_library('ffap',
    ffap_sources,
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['ffap'], deps['m']],
    override_options: ['c_std=c99'])
