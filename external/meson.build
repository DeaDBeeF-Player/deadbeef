# Bundled external libraries which are built from here (mp4p is a submodule, so its build is not inside it)

mp4p_inc = include_directories('mp4p/include')

mp4p_lib = static_library('mp4p',
    files(run_command(glob_cmd, meson.current_source_dir(), 'mp4p/src/*.c', check: true).stdout().splitlines()),
    include_directories: [mp4p_inc, ddb_inc],
    override_options: ['c_std=c99'],
    pic: true)

mp4p_dep = declare_dependency(link_with: mp4p_lib, include_directories: mp4p_inc)
