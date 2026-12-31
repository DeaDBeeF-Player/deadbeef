# The unit tests: one program, "runtests", which "meson test" builds and runs; a plain build
# doesn't. A part of the suites: GTEST_FILTER='PlaylistTests.*' meson test -C BUILDDIR
#
# It has its own copy of the sources, compiled without config.h and with its own flags, whatever features are chosen.

tests_feature = get_option('tests').require(fs.is_file('../external/googletest/googletest/src/gtest-all.cc'),
    error_message: 'tests: the external/googletest submodule is missing')
tests_feature = tests_feature.require(not is_windows, error_message: 'tests are not ported to Windows')
test_deps = []
foreach name : ['mad', 'mpg123', 'curl', 'zip', 'zlib', 'jansson', 'dispatch']
    tests_feature = tests_feature.require(deps[name].found(), error_message: 'tests: "@0@" is missing'.format(name))
    test_deps += deps[name]
endforeach
have_tests = tests_feature.allowed()
if not have_tests
    subdir_done()
endif

test_sources = files(run_command(glob_cmd, meson.current_source_dir(),
    '*.c',
    '--add=gtest-runner.cpp',
    '*Tests.cpp',
    '--add=../external/googletest/googletest/src/gtest-all.cc',
    '../external/mp4p/src/*.c',
    '../external/wcwidth/*.c',
    '--add=../plugins/aac/aac.c', # fakeaacdecoder.c has its decoder
    '--add=../plugins/aac/aac_decoder_wrap.c',
    '--add=../plugins/aac/aac_parser.c',
    '../plugins/alac/*.c',
    '--add=../plugins/alsa/alsaformat.c',
    '--add=../plugins/artwork/cachepath.c', # artworkplugin.c has the rest of the plugin
    '--add=../plugins/artwork/coverinfo.c',
    '--add=../plugins/ffap/ffap.c', # without HAVE_CONFIG_H it needs no assembler code
    '--add=../plugins/ffmpeg/dsd2pcm.c', # the rest of the plugin needs FFmpeg
    '--add=../plugins/gtkui/converter/presetselection.c',
    '--add=../plugins/gtkui/covermanager/gobjcache.c',
    '--add=../plugins/gtkui/layoutmanager.c',
    '--add=../plugins/gtkui/medialib/medialibtreestate.c',
    '--add=../plugins/gtkui/playlistfile.c',
    '--add=../plugins/gtkui/trkproperties_edit.c',
    '--add=../plugins/gtkui/trkproperties_write.c',
    '--add=../plugins/rg_scanner/rg_scanner.c',
    '--add=../plugins/rg_scanner/ebur128/ebur128.c',
    '../plugins/m3u/*.c',
    '--add=../plugins/medialib/scriptable_tfquery.c',
    '../plugins/mp3/*.c',
    '../plugins/nullout/*.c',
    '../plugins/shellexec/*.c',
    '--add=../plugins/sid/sldb.c',
    '../plugins/tta/*.c',
    '../plugins/tta/libtta/*.c',
    '../plugins/vfs_curl/*.c',
    '../plugins/vfs_zip/*.c',
    '../shared/**/*.c',
    '../src/*.c',
    '../src/ConvertUTF/*.c',
    '../src/md5/*.c',
    '../src/scriptable/*.c',
    '../src/undo/*.c',
    '--exclude=../shared/scope/', # no test uses it
    '--exclude=../shared/windows/',
    '--exclude=../src/main.c',
    '--exclude=OggFlacTests.cpp', # below
    '--exclude=VorbisTagTests.cpp',
    '--exclude=OpusTagTests.cpp',
    '--exclude=OgaDecoderTests.cpp',
    check: true).stdout().split())

# The tests of the vorbis, opus and flac plugins are left out without their libraries
test_libs = []
flac_test_args = []
if build['liboggedit'] and build['flac']
    test_sources += files('OggFlacTests.cpp', '../plugins/flac/flac.c')
    test_deps += [deps['flac'], deps['ogg']]
    test_libs += liboggedit_lib
    flac_test_args += '-DUSE_OGGEDIT=1'
endif
if build['liboggedit'] and deps['vorbis'].found()
    test_sources += files('VorbisTagTests.cpp', '../plugins/vorbis/vorbis.c')
    test_deps += [deps['vorbis'], deps['ogg']]
    test_libs += liboggedit_lib
endif
if build['liboggedit'] and deps['opus'].found()
    test_sources += files('OpusTagTests.cpp', '../plugins/opus/opus.c')
    test_deps += [deps['opus'], deps['ogg']]
    test_libs += liboggedit_lib
endif
if build['liboggedit'] and build['flac'] and deps['vorbis'].found() and deps['opus'].found()
    test_sources += files('OgaDecoderTests.cpp')
endif

test_inc = include_directories(
    'fakeglib', # stands in for the header of GObject
    'fakeportaudio', # stands in for the header of PortAudio
    'fakealsa', # and the headers of ALSA and PulseAudio
    'fakepulse',
    '../external/googletest/googletest',
    '../external/googletest/googletest/include',
    '../external/googletest/googlemock/include',
    '../external/mp4p/include',
    '../shared',
    '..',
    '../src',
    '../include',
    '../src/ConvertUTF',
    '../src/scriptable',
    '../plugins/coreaudio',
    '../plugins/tta/libtta')

test_args = [
    # undo the arguments of all targets
    '-UHAVE_CONFIG_H',
    '-UDDB_WARN_DEPRECATED',
    '-UPREFIX', '-DPREFIX=""',
    '-ULIBDIR', '-DLIBDIR=""',
    '-UDOCDIR', '-DDOCDIR=""',

    '-fblocks',
    '-fcommon',
    '-gdwarf',
    '-D_FORTIFY_SOURCE=0',
    '-DHAVE_LOG2=1',
    '-DVERSION=""',
    '-DUSE_LIBMAD',
    '-DUSE_LIBMPG123',
    '-DXCTEST',
    '-DGOOGLETEST_STATIC',
] + flac_test_args
if staticlink
    # after the headers which stand in for those of the libraries
    test_args += '-isystem' + static_deps / 'include'
endif

# plugin_cpp_dep: static builds link C++ with apgcc, which doesn't add the C++ library
test_deps += [deps['dl'], deps['m'], deps['threads'], plugin_cpp_dep]
# b_ndebug: the tests have asserts in a release build too
test_options = ['c_std=c99', 'cpp_std=c++17', 'optimization=3', 'debug=true', 'b_ndebug=false']

runtests = executable('runtests', test_sources,
    include_directories: test_inc,
    c_args: test_args,
    cpp_args: test_args,
    link_with: test_libs,
    dependencies: test_deps,
    override_options: test_options,
    build_by_default: false)

# "runtests" converts text with the code for macOS (ConvertUTF); this one has the tests of junklib with iconv, which is
# used on Linux and Windows. Everything else is the same, and not compiled again.
have_iconv_tests = deps['iconv'].found()
if have_iconv_tests
    junklib_sources = files('../src/junklib.c', 'JunklibTests.cpp')
    common_sources = []
    # (gobjcache.c needs the functions in GObjectCacheTests.cpp)
    foreach source : test_sources
        name = fs.name(source)
        if name not in ['junklib.c', 'gobjcache.c'] and not name.endswith('Tests.cpp')
            common_sources += source
        endif
    endforeach
    runtests_iconv = executable('runtests-iconv', junklib_sources,
        objects: runtests.extract_objects(common_sources),
        include_directories: test_inc,
        c_args: test_args + '-DHAVE_ICONV=1',
        cpp_args: test_args + '-DHAVE_ICONV=1',
        link_with: test_libs,
        dependencies: [test_deps, deps['iconv']],
        override_options: test_options,
        build_by_default: false)
endif

# A fresh copy of the test data for every run
test_workdir = meson.current_build_dir() / 'run'
copy_args = []
test_env = environment()
if staticlink
    copy_args = ['--libs', static_deps / 'lib']
    test_env.prepend('LD_LIBRARY_PATH', test_workdir / 'lib')
endif
test_data = custom_target('test-data',
    command: [python3, files('../meson/copy_test_data.py'), meson.current_source_dir(), test_workdir, '@OUTPUT@',
        copy_args],
    output: 'test-data.stamp',
    build_always_stale: true,
    build_by_default: false)

test('runtests', runtests,
    protocol: 'gtest',
    workdir: test_workdir,
    env: test_env,
    depends: test_data,
    timeout: 300)

if have_iconv_tests
    test('runtests-iconv', runtests_iconv,
        protocol: 'gtest',
        workdir: test_workdir,
        env: test_env,
        depends: test_data,
        is_parallel: false, # uses the same files as "runtests"
        timeout: 300)
endif
