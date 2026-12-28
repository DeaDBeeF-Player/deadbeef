if not build['sid']
    subdir_done()
endif

# libsidplayfp and its reSIDfp engine are submodules. The other builders (exsid, hardsid, usbsid, ...) need hardware.
sidplayfp = '../../external/libsidplayfp/src'
residfp = '../../external/libresidfp/src'
sid_sources = files(run_command(glob_cmd, meson.current_source_dir(), '*.c', '*.cpp',
    sidplayfp / '*.cpp',
    sidplayfp / 'c64/**/*.cpp',
    sidplayfp / 'sidplayfp/*.cpp',
    sidplayfp / 'sidtune/*.cpp',
    sidplayfp / 'utils/*.cpp',
    sidplayfp / 'builders/residfp-builder/*.cpp',
    sidplayfp / 'builders/sidlite-builder/**/*.cpp',
    residfp / '*.cpp',
    residfp / '*.cc',
    residfp / 'resample/*.cpp',
    residfp / 'residfp/*.cpp',
    # unit tests and a benchmark of the upstream projects
    '--exclude=*/test/*',
    '--exclude=*/resample/test.cpp',
    check: true).stdout().split())
if staticlink and host_machine.system() == 'linux'
    sid_sources += files('compat/old_libstdcxx.cpp')
endif

sid_cpp_args = [
    # libsidplayfp headers would otherwise include DeaDBeeF's config.h, whose PACKAGE_*/VERSION macros conflict
    # with the ones defined here
    '-UHAVE_CONFIG_H',
    '-DHAVE_CXX17',
    '-DHAVE_STRCASECMP=1',
    '-DHAVE_STRNCASECMP=1',
    '-DNDEBUG',
    '-DVERSION="3.1.2"',
    '-DPACKAGE_NAME="libsidplayfp"',
    '-DPACKAGE_VERSION="3.1.2"',
    '-DPACKAGE_URL="https://github.com/libsidplayfp/libsidplayfp/"',
    '-I' + meson.current_source_dir() / sidplayfp / 'sidtune',
    '-I' + meson.current_source_dir() / sidplayfp / 'builders/residfp-builder',
    '-I' + meson.current_source_dir() / residfp,
]

# -pthread is on the link line of static builds only: with the -nostdlib of a system C++ link it adds no libpthread,
# with apgcc it does
sid_threads = staticlink ? deps['threads'] : deps['threads'].partial_dependency(compile_args: true)

shared_library('sid',
    sid_sources,
    kwargs: plugin_kwargs,
    include_directories: [include_directories(sidplayfp), ddb_inc],
    cpp_args: sid_cpp_args,
    # no plugin_cpp_dep: static builds don't link libstdc++ to it, the plugin gets it through libdispatch
    dependencies: [plugin_export['sid'], sid_threads, deps['m']],
    override_options: ['c_std=c99', 'cpp_std=c++17'])
