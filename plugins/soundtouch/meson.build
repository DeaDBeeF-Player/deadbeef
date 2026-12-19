if not build['soundtouch']
    subdir_done()
endif

soundtouch_cpp_args = []
if is_x86 and cc.has_argument('-msse2')
    soundtouch_cpp_args += '-msse2'
endif

# The x86 specific sources are empty on other architectures
shared_library('ddb_soundtouch',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '*.cpp', 'soundtouch/source/SoundTouch/*.cpp',
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('soundtouch/include'), ddb_inc],
    cpp_args: soundtouch_cpp_args,
    dependencies: [plugin_export['ddb_soundtouch'], plugin_cpp_dep, deps['m']],
    override_options: ['c_std=c99'])
