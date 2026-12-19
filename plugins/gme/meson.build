if not build['gme']
    subdir_done()
endif

gme_path = 'game-music-emu-0.6pre'
# Excluded: files which are #included by others (higan/smp/memory.cpp and timing.cpp, chips/opl.c), and the ones
# which the plugin doesn't use (higan disassembler, gme_custom_dprintf.c, the VGMPlay command line player)
gme_sources = files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '*.cpp',
    gme_path / 'gme/*.cpp',
    gme_path / 'gme/higan/**/*.cpp',
    gme_path / 'vgmplay/VGMPlay/*.c',
    gme_path / 'vgmplay/VGMPlay/chips/*.c',
    '--exclude', '*/higan/processor/spc700/disassembler.cpp',
    '--exclude', '*/higan/smp/memory.cpp',
    '--exclude', '*/higan/smp/timing.cpp',
    '--exclude', '*/VGMPlay/VGMPlayUI.c',
    '--exclude', '*/VGMPlay/vgm2pcm.c',
    '--exclude', '*/VGMPlay/chips/opl.c',
    check: true).stdout().splitlines())

gme_args = ['-DGME_VERSION_055']

shared_library('gme',
    gme_sources,
    kwargs: plugin_kwargs,
    include_directories: [include_directories(gme_path), ddb_inc],
    c_args: gme_args,
    cpp_args: gme_args + ['-I' + meson.current_source_dir() / gme_path / 'gme',
        '-fno-exceptions', '-fno-rtti', '-fno-unwind-tables'],
    dependencies: [plugin_export['gme'], plugin_cpp_dep, deps['zlib'], deps['m']],
    override_options: ['c_std=c99'])
