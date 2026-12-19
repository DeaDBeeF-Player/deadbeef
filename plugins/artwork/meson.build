if not build['artwork']
    subdir_done()
endif

artwork_args = []
artwork_exclude = []
artwork_deps = [plugin_export['artwork'], shared_dep, deps['dispatch']]

# embedded covers of the formats which have a plugin
if build['flac']
    artwork_args += '-DUSE_METAFLAC'
    artwork_deps += deps['flac']
endif
if build['vorbis']
    artwork_args += '-DUSE_OGG=1'
    artwork_deps += deps['vorbis']
else
    artwork_exclude += ['--exclude', 'artwork_ogg.c']
endif
if build['opus']
    artwork_args += '-DUSE_OPUS=1'
    artwork_deps += deps['opus']
else
    artwork_exclude += ['--exclude', 'artwork_opus.c']
endif
# libogg after the libraries which need it (static archives)
if build['vorbis']
    artwork_deps += deps['ogg']
endif

# downloading
if build['artwork_network']
    artwork_args += '-DUSE_VFS_CURL'
    artwork_deps += deps['jansson']
else
    foreach file : ['albumartorg.c', 'escape.c', 'musicbrainz.c', 'wos.c']
        artwork_exclude += ['--exclude', file]
    endforeach
endif

shared_library('artwork',
    files(run_command(glob_cmd, meson.current_source_dir(), '*.c', artwork_exclude,
        check: true).stdout().splitlines()),
    kwargs: plugin_kwargs,
    c_args: artwork_args,
    dependencies: artwork_deps,
    override_options: ['c_std=c99'])

install_headers('artwork.h', install_dir: ddb_sdkdir)
