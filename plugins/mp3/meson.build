if not build['mp3']
    subdir_done()
endif

mp3_args = []
mp3_exclude = []
mp3_deps = [plugin_export['mp3'], deps['m']]
foreach backend : ['mad', 'mpg123']
    if build['lib' + backend]
        mp3_args += '-DUSE_LIB@0@=1'.format(backend.to_upper())
        mp3_deps += deps[backend]
    else
        mp3_exclude += '--exclude=mp3_@0@.c'.format(backend)
    endif
endforeach

shared_library('mp3',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', mp3_exclude, check: true).stdout().split()),
    files('../../shared/tagpriority.c'),
    kwargs: plugin_kwargs,
    c_args: mp3_args,
    include_directories: ddb_inc,
    dependencies: mp3_deps,
    override_options: ['c_std=c99'])
