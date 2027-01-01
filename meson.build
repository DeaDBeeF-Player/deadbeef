project('deadbeef', 'c', 'cpp',
    # build_data/VERSION is a single DDB_VERSION=x.y.z line
    version: run_command('cut', '-d=', '-f2', 'build_data/VERSION', check: true).stdout().strip(),
    meson_version: '>=0.61',
    default_options: [
        # -g -O2 and no warning options
        'buildtype=debugoptimized',
        'warning_level=0',
        # $prefix/lib, not the multiarch folder which Meson picks on Debian
        'libdir=lib',
        # Every library named is a NEEDED entry (apgcc adds its own --as-needed in static builds), and undefined
        # symbols don't fail the link: not every plugin resolves everything, least of all in static builds
        'b_asneeded=false',
        'b_lundef=false',
        # NDEBUG, in all targets, with --buildtype=release (and plain). The unit tests keep their asserts.
        'b_ndebug=if-release',
    ])

fs = import('fs')

# Reading the file makes Meson reconfigure when the version changes
assert(fs.read('build_data/VERSION').strip() == 'DDB_VERSION=' + meson.project_version(),
    'build_data/VERSION must be a single DDB_VERSION=x.y.z line')

# The sources include "../../config.h": one in the source folder would be picked before the generated one
if fs.exists('config.h')
    error('Remove config.h from the source folder (left by an in-tree build of an older version)')
endif

#### Compilers

cc = meson.get_compiler('c')
cxx = meson.get_compiler('cpp')

clang_message = '''Clang is required to build DeaDBeeF, but the @0@ compiler is "@1@".
Set up a new build folder with: CC=clang CXX=clang++ OBJC=clang meson setup BUILDDIR'''
if cc.get_id() != 'clang'
    error(clang_message.format('C', cc.get_id()))
endif
if cxx.get_id() != 'clang'
    error(clang_message.format('C++', cxx.get_id()))
endif
if not cc.has_argument('-fblocks')
    error('The C compiler does not support -fblocks')
endif

# Only CocoaUI is in Objective-C. Without clang for it, "auto" leaves CocoaUI out, and "enabled" is an error.
want_objc = false
require_objc = false
foreach name : host_machine.system() == 'windows' ? ['cocoaui_windows'] : ['cocoaui_gtk3', 'cocoaui_gtk4']
    want_objc = want_objc or not get_option(name).disabled()
    require_objc = require_objc or get_option(name).enabled()
endforeach
have_objc = false
if want_objc
    if add_languages('objc', native: false, required: require_objc)
        objc = meson.get_compiler('objc')
        have_objc = objc.get_id() == 'clang'
        if require_objc and not have_objc
            error(clang_message.format('Objective-C', objc.get_id()))
        endif
    endif
    if not have_objc
        message('CocoaUI is not built: the Objective-C compiler is not clang. Set up a new build folder with OBJC=clang')
    endif
endif

#### Host

cpu = host_machine.cpu_family()
is_windows = host_machine.system() == 'windows'
is_x86 = cpu == 'x86' or cpu == 'x86_64'

# ffap is assembled with nasm on x86; see plugins/ffap
have_nasm = false
if is_x86 and not get_option('ffap').disabled()
    # Not add_languages('nasm'), which needs Meson 0.64
    nasm = find_program('nasm', required: get_option('ffap'))
    have_nasm = nasm.found()
endif

#### Options

staticlink = get_option('staticlink')
nls = get_option('nls')
portable = staticlink and get_option('portable') != 'false'
portable_full = staticlink and get_option('portable') == 'full'
if get_option('portable') != 'false' and not staticlink
    warning('The "portable" option has no effect without "staticlink"')
endif

#### Default plugins
# Used when the configuration doesn't name an output or GUI plugin; if the plugin is not available, the core falls back
# to another one: the GUI to GTK3, GTK2, or any other, and the output to the first plugin it finds (see
# shared/default_plugins.h). The default GUI plugin is set below, it depends on what is built.

default_output_plugin = get_option('default_output_plugin')
if default_output_plugin == ''
    if is_windows
        default_output_plugin = 'portaudio'
    elif host_machine.system() == 'darwin'
        default_output_plugin = 'coreaudio'
    else
        default_output_plugin = 'alsa'
    endif
endif

#### Installation folders
# Relative ones are for install_dir:, the absolute ones are compiled into the binaries

prefix = get_option('prefix')
ddb_bindir = get_option('bindir')
ddb_libdir = get_option('libdir')
ddb_plugindir = ddb_libdir / 'deadbeef'
ddb_datadir = get_option('datadir')
ddb_pkgdatadir = ddb_datadir / 'deadbeef'
ddb_pixmapdir = ddb_pkgdatadir / 'pixmaps'
ddb_docdir = ddb_datadir / 'doc' / 'deadbeef'
ddb_localedir = get_option('localedir')
ddb_sdkdir = get_option('includedir') / 'deadbeef'
# Windows has everything next to the executable; scripts/windows_postbuild.sh completes that folder
if is_windows
    ddb_bindir = prefix
    ddb_plugindir = 'plugins'
    ddb_pixmapdir = 'pixmaps'
    ddb_localedir = 'locale'
endif

#### Helpers

python3 = find_program('python3')
# File lists for meson.build files, see the description in meson/list_files.py
glob_cmd = [python3, meson.project_source_root() / 'meson' / 'list_files.py']

#### Dependencies, features, config.h

subdir('meson/deps')
subdir('meson/features')

default_gui_plugin = get_option('default_gui_plugin')
if default_gui_plugin == ''
    if is_windows
        default_gui_plugin = 'cocoaui_windows'
    elif build['cocoaui-gtk3']
        default_gui_plugin = 'cocoaui_GTK3'
    else
        default_gui_plugin = 'GTK3'
    endif
endif

conf = configuration_data()

# Versions and package names (used by sources and by bundled libraries)
conf.set_quoted('PACKAGE', 'deadbeef')
conf.set_quoted('PACKAGE_NAME', 'deadbeef')
conf.set_quoted('PACKAGE_TARNAME', 'deadbeef')
conf.set_quoted('PACKAGE_VERSION', meson.project_version())
conf.set_quoted('PACKAGE_STRING', 'deadbeef ' + meson.project_version())
conf.set_quoted('PACKAGE_BUGREPORT', '')
conf.set_quoted('PACKAGE_URL', '')
conf.set_quoted('VERSION', meson.project_version())
# The version for the user to read. Release candidates and the release have the same version, the commit tells them apart.
git_revision = get_option('git_revision')
conf.set_quoted('VERSION_DETAILS',
    meson.project_version() + (git_revision == '' ? '' : ' (' + git_revision + ')'))

conf.set('ARCH_X86_32', cpu == 'x86' ? 1 : false)
conf.set('ARCH_X86_64', cpu == 'x86_64' ? 1 : false)
conf.set('ARCH_AARCH64', cpu == 'aarch64' ? 1 : false)
conf.set('ARCH_PPC_32', cpu == 'ppc' ? 1 : false)
conf.set('ARCH_PPC_64', cpu == 'ppc64' ? 1 : false)
conf.set('ARCH_UNKNOWN', ['x86', 'x86_64', 'aarch64', 'ppc', 'ppc64'].contains(cpu) ? false : 1)
conf.set('WORDS_BIGENDIAN', host_machine.endian() == 'big' ? 1 : false)

if is_x86
    conf.set('HAVE_SSE2', cc.has_argument('-msse2') ? 1 : false)
    conf.set('HAVE_SSE3', cc.has_argument('-msse3') ? 1 : false)
endif

foreach header : ['alloca.h', 'inttypes.h', 'limits.h', 'memory.h', 'stdint.h', 'stdlib.h', 'string.h', 'strings.h',
        'sys/cdefs.h', 'sys/soundcard.h', 'sys/types.h', 'sys/wait.h', 'unistd.h']
    conf.set('HAVE_' + header.underscorify().to_upper(), cc.has_header(header) ? 1 : false)
endforeach
conf.set('HAVE_VISIBILITY', 1) # clang always has it
conf.set('HAVE_LOG2', cc.has_function('log2', dependencies: deps['m'], prefix: '#include <math.h>') ? 1 : false)
conf.set('HAVE_MKSTEMPS', cc.has_function('mkstemps', prefix: '#define _GNU_SOURCE\n#include <stdlib.h>') ? 1 : false)
conf.set('HAVE_ICONV', deps['iconv'].found() ? 1 : false)
conf.set('HAVE_COREAUDIO', build['coreaudio'] ? 1 : false)

conf.set('ENABLE_NLS', nls ? 1 : false)
conf.set('STATICLINK', staticlink ? 1 : false)
conf.set('PORTABLE', portable ? 1 : false)
conf.set('PORTABLE_FULL', portable_full ? 1 : false)
conf.set('USE_ABSTRACT_SOCKET_NAME', get_option('abstract_socket') ? 1 : false)

configure_file(output: 'config.h', configuration: conf)

#### Arguments of all targets

# config.h is in the root of the build folder; sources in subfolders also include it as "../../config.h"
common_args = [
    '-I' + meson.project_build_root(),
    '-DHAVE_CONFIG_H',
    '-D_GNU_SOURCE',
    '-DDDB_WARN_DEPRECATED=1',
    # Meson builds for Linux and Windows, which have no Metal: the visualizations are drawn in software
    '-DDISABLE_METAL=1',
    '-DDDB_DEFAULT_OUTPUT_PLUGIN="@0@"'.format(default_output_plugin),
    '-DDDB_DEFAULT_GUI_PLUGIN="@0@"'.format(default_gui_plugin),
]
if portable
    common_args += ['-DPREFIX=donotuse', '-DLIBDIR=donotuse', '-DDOCDIR=donotuse']
else
    common_args += [
        '-DPREFIX="@0@"'.format(prefix),
        '-DLIBDIR="@0@"'.format(prefix / ddb_libdir),
        '-DDOCDIR="@0@"'.format(prefix / ddb_docdir),
    ]
endif
languages = ['c', 'cpp']
if have_objc
    languages += 'objc'
endif
add_project_arguments(common_args, language: languages)
# libdispatch is on every link line
add_project_link_arguments('-ldispatch', language: languages)
# Meson turns the libstdc++ assertions on unless b_ndebug is set: keep them off
add_project_arguments('-U_GLIBCXX_ASSERTIONS', language: 'cpp')

# Additional c_args of the core (src/)
core_c_args = ['-DLOCALEDIR="@0@"'.format(prefix / ddb_localedir)]

#### Platform

# Every binary links platform_dep
platform_dep = declare_dependency()
if is_windows
    subdir('shared/windows')
endif

#### Plugin conventions

subdir('meson/plugins')

# The public API, <deadbeef/...>
ddb_inc = include_directories('include')

#### Targets
# Each part adds its subdir() here, in dependency order (shared and the external libraries first, then src, plugins,
# data, translations, tests). What they can use:
#   build['<name>']   whether a plugin or feature is built (names as in the summary, see meson/features)
#   deps['<name>']    dependencies (meson/deps)
#   plugin_kwargs, plugin_export['<file name>']   how to declare a plugin (meson/plugins)
#   glob_cmd          file lists (meson/list_files.py)
# Plugins which are to be compiled with -std=c99 need override_options: ['c_std=c99'] or c_args: '-std=c99'.
#   ddb_inc          the public API headers
#   mp4p_dep         external/mp4p
#   shared_dep       everything in shared/ (also brings ddb_inc, mp4p_dep and -fblocks, but no libraries: a target
#                    which uses blocks or libm adds deps['dispatch'] or deps['m'] itself)

subdir('external')
subdir('shared')
subdir('src')

# Every plugins/<name> with a meson.build. liboggedit goes first: other plugins link it.
subdir('plugins/liboggedit')
foreach file : run_command(glob_cmd, meson.project_source_root(), 'plugins/*/meson.build',
        '--exclude=plugins/liboggedit/meson.build', check: true).stdout().split()
    subdir(fs.parent(file))
endforeach

#### Data

subdir('icons')
subdir('pixmaps')
subdir('po')

if not is_windows # scripts/windows_postbuild.sh copies the documents
    install_data('README.md','help.txt', 'about.txt', 'translators.txt', 'ChangeLog', 'COPYING.GPLv2',
        'COPYING.LGPLv2.1',
        install_dir: ddb_docdir,
        install_mode: 'rw-r--r--')
    # README.md links to these
    install_data('docs/BUILDING_LINUX.md', 'docs/BUILDING_MACOS.md', 'docs/BUILDING_WINDOWS.md',
        install_dir: ddb_docdir / 'docs',
        install_mode: 'rw-r--r--')

    # The desktop files have no substitutions, and their translations are written by hand
    install_data('deadbeef.desktop.in', 'deadbeef_enqueue.desktop.in',
        rename: ['deadbeef.desktop', 'deadbeef_enqueue.desktop'],
        install_dir: ddb_datadir / 'applications',
        install_mode: 'rw-r--r--')
endif

test('app-icon', python3, args: files('scripts/app_icon_test.py'))

# The public API, for building plugins (the headers of plugins are installed by their meson.build)
install_headers('include/deadbeef/deadbeef.h', install_dir: ddb_sdkdir, install_mode: 'rw-r--r--')

# Static builds are shipped with some libraries of static-deps and have to run on old distributions. They use the libstdc++ of
# the system: its limits are the versions of GCC 6, the newest which a plugin needs. Ubuntu 18.04 has a newer one.
if staticlink and host_machine.system() == 'linux'
    libstdcxx = run_command(cxx.cmd_array(), '-print-file-name=libstdc++.so.6', check: true).stdout().strip()
    meson.add_install_script(python3, meson.project_source_root() / 'meson' / 'static_install.py',
        static_deps / 'lib', ddb_bindir, ddb_libdir, libstdcxx,
        'GLIBC_2.17', 'GCC_4.8.0', 'GLIBCXX_3.4.22', 'CXXABI_1.3.10')
    test('static-install', python3, args: files('meson/static_install_test.py'))
    test('portable-postbuild', python3, args: files('meson/portable_postbuild_test.py'))
    test('symbol-versions', python3, args: files('meson/symbol_versions_test.py'))
endif

#### Source tarball

meson.add_dist_script(python3, meson.project_source_root() / 'meson' / 'dist.py')

#### Tests

subdir('Tests')

#### Summary

summary({
    'prefix': prefix,
    'libdir': prefix / ddb_libdir,
    'static linking': staticlink,
    'portable': get_option('portable'),
    'localization': nls,
    'default output plugin': default_output_plugin,
    'default GUI plugin': default_gui_plugin,
    'abstract socket': get_option('abstract_socket'),
    'unit tests': have_tests,
}, section: 'Configuration', bool_yn: true)

plugin_summary = {}
foreach name : summary_order
    plugin_summary += {name: build[name]}
endforeach
summary(plugin_summary, section: 'Plugin Summary', bool_yn: true)
