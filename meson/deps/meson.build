# All external dependencies, as deps['<name>']: a dependency object, not found if anything of it is missing.
#
# Keys of a table entry:
#   pkg           pkg-config modules, "name" or "name|>=version". Without it the libraries are searched by name.
#   libs          libraries, when there is no pkg
#   headers       headers to check, when there is no pkg (and in static builds)
#   static_libs   libraries of a static build (default: libs), in link order
#   static_inc    include folders of a static build, relative to static_deps
#   static_cargs  additional compile arguments of a static build
#
# A static build (-Dstaticlink=true) uses no pkg-config: the .pc files of static-deps have prefixes of the machine they
# were built on, and do not list everything needed to link statically. The libraries are linked by name, so the compiler
# must find static-deps by itself: CFLAGS/CXXFLAGS/OBJCFLAGS="-I<static_deps>/include" and LDFLAGS="-L<static_deps>/lib
# -L<static_deps>/lib/<triplet>" in the environment, or c_args, c_link_args etc. in a cross or native file (required
# for cross builds). The same as scripts/static_build.sh does for configure.

static_triplets = {'x86': 'i386-linux-gnu', 'x86_64': 'x86_64-linux-gnu', 'aarch64': 'aarch64-linux-gnu'}
static_dirnames = {'x86': 'lib-x86-32', 'x86_64': 'lib-x86-64', 'aarch64': 'lib-aarch64'}
static_triplet = static_triplets.get(cpu, cpu + '-linux-gnu')

static_deps = get_option('static_deps')
if static_deps == ''
    static_deps = meson.project_source_root() / 'static-deps' / static_dirnames.get(cpu, 'lib-' + cpu)
endif
if staticlink and not fs.is_dir(static_deps)
    error('staticlink: no static-deps folder "@0@", see the "static_deps" option'.format(static_deps))
endif

# Libraries without a .pc file in the distributions, or searched by name by autotools too
dep_table = {
    'm': {'libs': ['m']},
    'dispatch': {'libs': ['dispatch', 'BlocksRuntime'], 'headers': ['dispatch/dispatch.h', 'Block.h'],
        'cargs': ['-fblocks']},
    'zlib': {'libs': ['z'], 'headers': ['zlib.h']},
    'zip': {'pkg': ['libzip'], 'libs': ['zip', 'z'], 'headers': ['zip.h']},
    'jansson': {'pkg': ['jansson'], 'libs': ['jansson'], 'headers': ['jansson.h']},
    'curl': {'libs': ['curl'], 'static_libs': ['pthread', 'rt', 'curl', 'z'], 'headers': ['curl/curl.h']},

    'alsa': {'pkg': ['alsa'], 'libs': ['asound'], 'headers': ['alsa/asoundlib.h']},
    'pulse': {'pkg': ['libpulse-simple'], 'libs': ['pulse-simple'], 'headers': ['pulse/simple.h']},
    'pipewire': {'pkg': ['libpipewire-0.3'], 'libs': ['pipewire-0.3'], 'headers': ['pipewire/pipewire.h'],
        'static_inc': ['include/pipewire-0.3', 'include/spa-0.2'], 'static_cargs': ['-D_REENTRANT']},

    'cdda': {'libs': ['cdio', 'cddb'],
        'static_libs': ['cdio', 'cdio_cdda', 'cdio_paranoia', 'udf', 'iso9660', 'cddb'],
        'headers': ['cdio/cdio.h', 'cddb/cddb.h']},
    'faad': {'libs': ['faad'], 'static_libs': ['faad', 'm'], 'headers': ['neaacdec.h']},
    'ffmpeg': {'pkg': ['libavformat|>=52.0.0', 'libavcodec|>=51.0.0', 'libavutil'],
        'libs': ['avformat', 'avcodec', 'avutil'],
        # configure also had -lpthread, before the archives, where --as-needed dropped it. Meson puts the libraries in
        # a --start-group, in which it would become a NEEDED entry.
        'static_libs': ['avformat', 'avcodec', 'avutil', 'z', 'opencore-amrnb', 'opencore-amrwb', 'opus', 'm'],
        'headers': ['libavformat/avformat.h', 'libavcodec/avcodec.h']},
    'flac': {'libs': ['FLAC'], 'static_libs': ['FLAC', 'm'], 'headers': ['FLAC/stream_decoder.h']},
    'mad': {'libs': ['mad'], 'headers': ['mad.h']},
    'mpg123': {'libs': ['mpg123'], 'headers': ['mpg123.h']},
    'ogg': {'libs': ['ogg'], 'static_libs': ['ogg', 'm'], 'headers': ['ogg/ogg.h']},
    'opus': {'pkg': ['opusfile'], 'libs': ['opusfile', 'opus', 'ogg', 'm'], 'headers': ['opusfile.h'],
        'static_inc': ['include/opus']},
    'samplerate': {'pkg': ['samplerate'], 'libs': ['samplerate', 'pthread', 'dl'], 'headers': ['samplerate.h']},
    'sndfile': {'libs': ['sndfile'], 'static_libs': ['sndfile', 'm'], 'headers': ['sndfile.h']},
    'vorbis': {'libs': ['vorbisfile', 'vorbis'], 'static_libs': ['vorbisfile', 'vorbis', 'ogg', 'm'],
        'headers': ['vorbis/vorbisfile.h']},
    'wavpack': {'libs': ['wavpack'], 'static_libs': ['wavpack', 'm'], 'headers': ['wavpack/wavpack.h']},

    'dbus': {'pkg': ['dbus-1'], 'libs': ['dbus-1', 'expat', 'rt'], 'headers': ['dbus/dbus.h'],
        'static_inc': ['include/dbus-1.0', 'lib/dbus-1.0/include']},
}

notfound = dependency('', required: false)
deps = {}

foreach name, entry : dep_table
    found = true
    parts = []
    cargs = entry.get('cargs', [])
    if entry.has_key('pkg') and not staticlink
        foreach module : entry['pkg']
            spec = module.split('|')
            part = dependency(spec[0], version: spec.length() > 1 ? [spec[1]] : [], required: false)
            found = found and part.found()
            parts += part
        endforeach
    else
        libs = entry['libs']
        if staticlink
            libs = entry.get('static_libs', libs)
            foreach dir : entry.get('static_inc', [])
                cargs += '-I' + static_deps / dir
            endforeach
            cargs += entry.get('static_cargs', [])
        endif
        foreach lib : libs
            part = cc.find_library(lib, required: false)
            found = found and part.found()
            parts += part
        endforeach
        foreach header : entry.get('headers', [])
            found = found and cc.has_header(header, args: cargs)
        endforeach
    endif
    if found
        deps += {name: declare_dependency(dependencies: parts, compile_args: cargs)}
    else
        deps += {name: notfound}
    endif
endforeach

# Built into Meson
deps += {
    'dl': dependency('dl', required: false),
    'threads': dependency('threads'),
    'iconv': dependency('iconv', required: false),
    'intl': nls ? dependency('intl') : notfound,
}

# libdispatch is mandatory
if not deps['dispatch'].found()
    error('libdispatch not found. Please install libdispatch (and its BlocksRuntime).')
endif

# libcdparanoia; used together with deps['cdda']
paranoia_args = ['-DUSE_PARANOIA']
paranoia_libs = []
if staticlink
    # Linked by deps['cdda'], which has them in the order of the static archives
    paranoia_args += '-DUSE_PARANOIA_10_2'
    paranoia_found = cc.find_library('cdio_cdda', required: false).found() \
        and cc.find_library('cdio_paranoia', required: false).found()
else
    paranoia_libs = ['cdda_interface', 'cdda_paranoia']
    if cc.has_header('cdda/cdda_interface.h')
        paranoia_args += '-DUSE_CDDA_SUBDIR'
    endif
endif
found = staticlink ? paranoia_found : true
parts = []
foreach lib : paranoia_libs
    part = cc.find_library(lib, required: false)
    found = found and part.found()
    parts += part
endforeach
if found
    deps += {'cdda_paranoia': declare_dependency(dependencies: parts, compile_args: paranoia_args)}
else
    deps += {'cdda_paranoia': notfound}
endif

#### CocoaUI
# libapekitten and the CocoaUI plugins take libdispatch and its BlocksRuntime from /usr/local/lib, where
# distributions don't have libdispatch and it is built from source: shared/Makefile.am and plugins/cocoaui/Makefile.am
# hard-coded -L and the rpath. With -L, that BlocksRuntime is taken rather than one of the distribution.
cocoaui_dispatch_libdir = '/usr/local/lib'
# The rpath is a link argument and not install_rpath, which Meson would put before the other entries: in static builds
# the $ORIGIN ones of apgcc have to be searched first, or libraries of /usr/local/lib would be taken instead of the
# shipped ones
cocoaui_link_args = ['-L' + cocoaui_dispatch_libdir, '-Wl,-rpath,' + cocoaui_dispatch_libdir]

#### GLib and GTK
# mpris, notify, gtk2 (gtkui), gtk3 (gtkui), cocoaui_gtk3, cocoaui_gtk4

glib_table = {
    'mpris': ['glib-2.0', 'gio-2.0', 'gio-unix-2.0', 'gthread-2.0'],
    'notify_glib': ['glib-2.0|>=2.26', 'gio-2.0', 'gdk-pixbuf-2.0'],
    'gtk2': ['gtk+-2.0|>=2.16', 'gthread-2.0', 'glib-2.0'],
    'gtk3': ['gtk+-3.0|>=3.0', 'gthread-2.0', 'glib-2.0', 'gio-2.0'],
    'cocoaui_gtk3': ['gtk+-3.0|>=3.24', 'cairo', 'pango', 'glib-2.0', 'gio-2.0'],
    'cocoaui_gtk4': ['gtk4', 'cairo', 'pango', 'glib-2.0', 'gio-2.0'],
}

if not staticlink
    foreach name, modules : glib_table
        # CocoaUI is off by default: don't look for its dependencies then
        wanted = not name.startswith('cocoaui') or not get_option(name).disabled()
        found = wanted
        parts = []
        if wanted
            foreach module : modules
                spec = module.split('|')
                part = dependency(spec[0], version: spec.length() > 1 ? [spec[1]] : [], required: false)
                found = found and part.found()
                parts += part
            endforeach
        endif
        if found
            deps += {name: declare_dependency(dependencies: parts)}
        else
            deps += {name: notfound}
        endif
    endforeach
else
    # Static builds have GTK under static_deps, with the flags which scripts/static_build.sh passes to configure
    gtk_inc = ['include/at-spi-2.0', 'include/at-spi2-atk/2.0', 'include/atk-1.0', 'include/cairo',
        'include/dbus-1.0', 'include/freetype2', 'include/gdk-pixbuf-2.0', 'include/gio-unix-2.0',
        'include/glib-2.0', 'include/harfbuzz', 'include/libpng12', 'include/libpng16', 'include/mirclient',
        'include/mircore', 'include/mircookie', 'include/pango-1.0', 'include/pixman-1', 'lib/dbus-1.0/include',
        'lib/glib-2.0/include', 'lib' / static_triplet / 'glib-2.0/include']
    gtk2_inc = gtk_inc + ['include/gtk-2.0', 'lib/gtk-2.0/include', 'lib' / static_triplet / 'gtk-2.0/include']
    gtk3_inc = gtk_inc + ['include/gtk-3.0']
    glib_libs = ['gio-2.0', 'gobject-2.0', 'gthread-2.0', 'glib-2.0']
    gtk2_libs = ['gtk-x11-2.0', 'pango-1.0', 'cairo', 'gdk-x11-2.0', 'gdk_pixbuf-2.0', 'gobject-2.0',
        'gthread-2.0', 'glib-2.0']
    gtk3_libs = ['gtk-3', 'gdk-3', 'pangocairo-1.0', 'pango-1.0', 'atk-1.0', 'cairo-gobject', 'cairo',
        'gdk_pixbuf-2.0'] + glib_libs

    root_310 = static_deps / 'gtk-3.10.8'
    root_216 = static_deps / 'gtk-2.16.0'
    if not fs.is_dir(root_216)
        root_216 = root_310 # aarch64
    endif
    root_324 = static_deps / 'gtk-3.24'

    # name: [root, include folders, libraries, header which must exist]
    static_glib_table = {
        'mpris': [root_310, gtk3_inc, ['glib-2.0', 'gio-2.0', 'gthread-2.0'], 'include/glib-2.0/glib.h'],
        'notify_glib': [root_216, gtk2_inc, ['gdk_pixbuf-2.0', 'gobject-2.0', 'gthread-2.0', 'glib-2.0'],
            'include/glib-2.0/glib.h'],
        'gtk2': [root_216, gtk2_inc, gtk2_libs, 'include/gtk-2.0/gtk/gtk.h'],
        'gtk3': [root_310, gtk3_inc, gtk3_libs, 'include/gtk-3.0/gtk/gtk.h'],
        'cocoaui_gtk3': [root_324, gtk3_inc, gtk3_libs, 'include/gtk-3.0/gtk/gtk.h'],
    }

    foreach name, entry : static_glib_table
        root = entry[0]
        if fs.exists(root / entry[3])
            cargs = []
            foreach dir : entry[1]
                if fs.is_dir(root / dir)
                    cargs += '-I' + root / dir
                endif
            endforeach
            largs = ['-L' + root / 'lib']
            if fs.is_dir(root / 'lib' / static_triplet)
                largs += '-L' + root / 'lib' / static_triplet
            endif
            if name == 'cocoaui_gtk3'
                largs += '-Wl,-rpath-link,' + root / 'lib'
            endif
            foreach lib : entry[2]
                largs += '-l' + lib
            endforeach
            deps += {name: declare_dependency(compile_args: cargs, link_args: largs)}
        else
            deps += {name: notfound}
        endif
    endforeach
    deps += {'cocoaui_gtk4': notfound} # no GTK4 in static-deps
endif
