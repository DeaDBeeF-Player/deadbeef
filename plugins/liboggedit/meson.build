# Ogg tag editing, a static library used by the flac, opus and vorbis plugins: liboggedit_dep

if not build['liboggedit']
    subdir_done()
endif

liboggedit_args = []
if cc.has_function('ogg_stream_flush_fill', dependencies: deps['ogg'])
    liboggedit_args += '-DHAVE_OGG_STREAM_FLUSH_FILL'
endif

liboggedit_lib = static_library('oggedit',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', check: true).stdout().splitlines()),
    c_args: liboggedit_args,
    include_directories: ddb_inc,
    dependencies: deps['ogg'],
    override_options: ['c_std=c99'],
    pic: true)

liboggedit_dep = declare_dependency(link_with: liboggedit_lib, dependencies: deps['ogg'])
