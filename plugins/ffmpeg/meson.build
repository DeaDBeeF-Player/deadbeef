if not build['ffmpeg']
    subdir_done()
endif

ffmpeg_sources = ['*.c']
if is_windows
    ffmpeg_sources += 'windows/*.c'
endif

shared_library('ffmpeg',
    files(run_command(glob_cmd, meson.current_source_dir(), ffmpeg_sources, check: true).stdout().split()),
    kwargs: plugin_kwargs,
    include_directories: ddb_inc,
    dependencies: [plugin_export['ffmpeg'], deps['ffmpeg'], deps['m']],
    override_options: ['c_std=c99'])
