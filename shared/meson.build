# Code used by the player and the plugins, in one static library: the linker takes only the object files which a binary
# refers to. Every consumer links shared_dep.

#
# It brings no libraries (Meson would add them to every consumer): which of them a binary links, its meson.build says.
shared_deps = [mp4p_dep, deps['dispatch'].partial_dependency(compile_args: true)]

# platformfile.h and platformprocess.h are implemented in posix/ and, for the compatibility layer, in windows/
shared_excludes = ['--exclude=windows/']
if is_windows
    shared_excludes += '--exclude=posix/'
endif

shared_lib = static_library('shared',
    files(run_command(glob_cmd, meson.current_source_dir(), '**/*.c', shared_excludes,
        check: true).stdout().split()),
    include_directories: ddb_inc,
    dependencies: shared_deps,
    override_options: ['c_std=c99'],
    pic: true)

shared_dep = declare_dependency(
    link_with: shared_lib,
    include_directories: [include_directories('.'), ddb_inc],
    dependencies: shared_deps)
