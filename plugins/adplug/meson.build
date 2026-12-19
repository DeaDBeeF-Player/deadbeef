if not build['adplug']
    subdir_done()
endif

shared_library('adplug',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '*.cpp', 'adplug/*.c', 'adplug/*.cpp',
        'libbinio/*.cpp', check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    include_directories: [include_directories('adplug', 'libbinio'), ddb_inc],
    cpp_args: ['-Dstricmp=strcasecmp', '-DVERSION="trunk_a6706ba"'],
    dependencies: [plugin_export['adplug'], plugin_cpp_dep, deps['m']],
    override_options: ['c_std=c99', 'cpp_std=c++11'])
