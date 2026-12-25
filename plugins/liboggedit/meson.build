# Ogg tag editing, a static library used by the flac, opus and vorbis plugins: liboggedit_dep

if not build['liboggedit']
    subdir_done()
endif

liboggedit_args = []
if cc.has_function('ogg_stream_flush_fill', dependencies: deps['ogg'])
    liboggedit_args += '-DHAVE_OGG_STREAM_FLUSH_FILL'
endif

liboggedit_lib = static_library('oggedit',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().split()),
    c_args: liboggedit_args,
    include_directories: ddb_inc,
    dependencies: deps['ogg'].partial_dependency(compile_args: true, includes: true),
    override_options: ['c_std=c99'],
    pic: true)

# Without libogg: flac links it, opus and vorbis get it through libopusfile and libvorbis.
# shared_lib has the platform_ functions.
liboggedit_dep = declare_dependency(link_with: [liboggedit_lib, shared_lib])
