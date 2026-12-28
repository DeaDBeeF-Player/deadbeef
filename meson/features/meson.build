# Decides what gets built: build['<name>'] is true or false for every name of the plugin summary (summary_order),
# plus 'liboggedit', 'artwork_network' and 'cdda_paranoia'. An "enabled" option with something missing fails here.

build = {}
missing = '@0@: "@1@" is missing'

# Plugins with no other conditions than their dependencies (deps: names in deps, option: default is the name,
# submodule: a file under external/ which is there when the submodule with the plugin is checked out)
simple_table = {
    'aac': {'deps': ['faad']},
    'adplug': {},
    'alac': {},
    'alsa': {'deps': ['alsa']},
    'cdda': {'deps': ['cdda']},
    'converter': {},
    'dca': {},
    'dsp_src': {'option': 'src', 'deps': ['samplerate']},
    'dumb': {},
    'ffmpeg': {'deps': ['ffmpeg']},
    'flac': {'deps': ['flac']},
    'gme': {'deps': ['zlib']},
    'gtkui3': {'option': 'gtk3', 'deps': ['gtk3', 'jansson']},
    'gtkui': {'option': 'gtk2', 'deps': ['gtk2', 'jansson']},
    'hotkeys': {},
    'lastfm': {'option': 'lfm', 'deps': ['curl']},
    'libretro': {'submodule': 'ddb_dsp_libretro/libretro.cpp'},
    'm3u': {},
    'medialib': {'deps': ['jansson']},
    'mms': {},
    'mono2stereo': {},
    'mpris': {'deps': ['mpris']},
    'musepack': {},
    'notify': {'deps': ['dbus', 'notify_glib']},
    'nullout': {},
    'opus': {'deps': ['opus', 'ogg']},
    'oss': {},
    'pipewire': {'deps': ['pipewire'], 'submodule': 'ddb_output_pw/pw.c'},
    'portaudio': {'deps': ['portaudio']},
    'psf': {'deps': ['zlib']},
    'pulse': {'deps': ['pulse']},
    'rgscanner': {},
    'sc68': {'deps': ['zlib']},
    'shellexec': {'deps': ['jansson']},
    'shn': {},
    'sid': {},
    'sndfile': {'deps': ['sndfile']},
    'soundtouch': {},
    'supereq': {},
    'tta': {},
    'vfs_curl': {'deps': ['curl']},
    'vfs_zip': {'deps': ['zlib', 'zip']},
    'vorbis': {'deps': ['vorbis', 'ogg']},
    'vtx': {},
    'waveout': {},
    'wavpack': {'deps': ['wavpack']},
    'wildmidi': {},
    'wma': {},
}

# The outputs of Windows are only nullout, portaudio and waveout
# mms is written for POSIX sockets, which the MinGW toolchain doesn't have. notify needs a D-Bus notification service,
# which Windows doesn't have. cdda is not shipped on Windows.
not_on_windows = ['alsa', 'cdda', 'mms', 'mpris', 'notify', 'oss', 'pipewire', 'pulse']
only_on_windows = ['portaudio', 'waveout']

foreach name, entry : simple_table
    feature = get_option(entry.get('option', name))
    if is_windows
        feature = feature.require(not not_on_windows.contains(name),
            error_message: name + ' is not available on Windows')
    else
        feature = feature.require(not only_on_windows.contains(name),
            error_message: name + ' is only built on Windows')
    endif
    foreach dep : entry.get('deps', [])
        feature = feature.require(deps[dep].found(), error_message: missing.format(name, dep))
    endforeach
    if entry.has_key('submodule')
        file = 'external' / entry['submodule']
        feature = feature.require(fs.is_file(meson.project_source_root() / file),
            error_message: missing.format(name, 'the ' + fs.parent(file) + ' submodule'))
    endif
    if name == 'oss'
        feature = feature.require(cc.has_header('sys/soundcard.h'),
            error_message: missing.format(name, 'sys/soundcard.h'))
    endif
    build += {name: feature.allowed()}
endforeach

have_gtk = build['gtkui'] or build['gtkui3']
# GTK plugins are built once per entry, as <name>_gtk<version> with deps['gtk<version>']
gtk_versions = []
if build['gtkui']
    gtk_versions += '2'
endif
if build['gtkui3']
    gtk_versions += '3'
endif

# Need a GTK version. The converter plugin itself doesn't (CocoaUI uses it too); only converter_gtk* does,
# see plugins/converter/meson.build
foreach name : ['lyrics', 'pltbrowser']
    feature = get_option(name).require(have_gtk, error_message: missing.format(name, 'gtk2 or gtk3'))
    build += {name: feature.allowed()}
endforeach

feature = get_option('shellexecui')
feature = feature.require(have_gtk, error_message: missing.format('shellexecui', 'gtk2 or gtk3'))
feature = feature.require(build['shellexec'], error_message: missing.format('shellexecui', 'shellexec'))
build += {'shellexecui': feature.allowed()}

feature = get_option('coreaudio').disable_auto_if(host_machine.system() != 'darwin')
have_coreaudio_h = false
if not feature.disabled()
    have_coreaudio_h = cc.has_header('CoreAudio/AudioHardware.h')
endif
build += {'coreaudio': feature.require(have_coreaudio_h,
    error_message: missing.format('coreaudio', 'CoreAudio/AudioHardware.h')).allowed()}

# mp3: at least one backend
have_mp3 = false
have_libmad = false
have_libmpg123 = false
mp3 = get_option('mp3')
if not mp3.disabled()
    have_libmad = get_option('libmad').require(deps['mad'].found(),
        error_message: missing.format('libmad', 'mad')).allowed()
    have_libmpg123 = get_option('libmpg123').require(deps['mpg123'].found(),
        error_message: missing.format('libmpg123', 'mpg123')).allowed()
    have_mp3 = mp3.require(have_libmad or have_libmpg123,
        error_message: missing.format('mp3', 'libmad or libmpg123')).allowed()
endif
build += {'mp3': have_mp3, '    libmad': have_libmad, '    libmpg123': have_libmpg123,
    'libmad': have_libmad, 'libmpg123': have_libmpg123}

have_paranoia = false
if build['cdda']
    have_paranoia = get_option('cdda_paranoia').require(deps['cdda_paranoia'].found(),
        error_message: missing.format('cdda_paranoia', 'libcdparanoia')).allowed()
endif
build += {'cdda_paranoia': have_paranoia}

feature = get_option('ffap')
if is_x86
    feature = feature.require(have_nasm, error_message: missing.format('ffap', 'nasm'))
endif
build += {'ffap': feature.allowed()}

have_artwork = false
have_artwork_network = false
artwork = get_option('artwork')
if not artwork.disabled()
    feature = get_option('artwork_network')
    feature = feature.require(build['vfs_curl'], error_message: missing.format('artwork_network', 'vfs_curl'))
    feature = feature.require(deps['jansson'].found(), error_message: missing.format('artwork_network', 'jansson'))
    have_artwork_network = feature.allowed()
    have_artwork = artwork.allowed()
endif
build += {'artwork': have_artwork, 'artwork_network': have_artwork_network}

# CocoaUI: one plugin per GTK version, the GTK4 one is disabled by default
# The plugins and libapekitten are built once per entry of cocoaui_versions, with deps['cocoaui_gtk<version>']
cocoaui_versions = []
foreach ver : ['3', '4']
    name = 'cocoaui_gtk' + ver
    feature = get_option(name)
    if is_windows
        feature = feature.require(false, error_message: name + ' is not available on Windows')
    endif
    if not feature.disabled()
        # ApeKitten's objc_msgSend is written in assembly, one file per architecture
        feature = feature.require(cpu == 'x86_64' or cpu == 'aarch64',
            error_message: missing.format(name, 'x86_64 or aarch64'))
        feature = feature.require(fs.is_dir(meson.project_source_root() / 'external/ApeKitten/runtime'),
            error_message: missing.format(name, 'the external/ApeKitten submodule'))
        feature = feature.require(have_objc, error_message: missing.format(name, 'clang for Objective-C (OBJC=clang)'))
        gtk_name = name == 'cocoaui_gtk4' ? 'GTK4 (libgtk-4-dev)' : 'GTK 3.24 or newer (libgtk-3-dev)'
        feature = feature.require(deps[name].found(), error_message: missing.format(name, gtk_name))
        foreach dep : ['jansson', 'curl', 'zlib']
            feature = feature.require(deps[dep].found(), error_message: missing.format(name, dep))
        endforeach
    endif
    # A clang which is too old builds a plugin which doesn't load
    if feature.allowed()
        asm = run_command(objc.cmd_array(), '-fobjc-runtime=gnustep-2.0', '-S', '-o', '-',
            meson.project_source_root() / 'meson' / 'check_objc_msgsend.m', check: false)
        feature = feature.require(
            asm.returncode() == 0 and not asm.stdout().contains('objc_msg_lookup_sender'),
            error_message: missing.format(name, 'a newer clang (18 or newer), which emits objc_msgSend'))
    endif
    build += {name.replace('_', '-'): feature.allowed()}
    if feature.allowed()
        cocoaui_versions += ver
    endif
endforeach

# CocoaUI on Windows: ApeKitten's Win32 backend, libapekitten.dll
feature = get_option('cocoaui_windows')
if not feature.disabled()
    feature = feature.require(is_windows, error_message: 'cocoaui_windows is only built on Windows')
    feature = feature.require(cpu == 'x86_64', error_message: missing.format('cocoaui_windows', 'x86_64'))
    feature = feature.require(
        fs.is_file(meson.project_source_root() / 'external/ApeKitten/runtime/dispatch_win32_bridge.c'),
        error_message: missing.format('cocoaui_windows', 'the external/ApeKitten submodule with its Windows backend'))
    feature = feature.require(deps['zlib'].found(), error_message: missing.format('cocoaui_windows', 'zlib'))
endif
build += {'cocoaui-windows': feature.allowed()}

build += {
    'stdio': true,
    # Ogg tag editing, a static library used by vorbis, opus and flac
    'liboggedit': deps['ogg'].found(),
}

summary_order = ['aac', 'adplug', 'alac', 'alsa', 'artwork', 'cdda', 'converter', 'coreaudio', 'dca', 'dsp_src',
    'dumb', 'ffap', 'ffmpeg', 'flac', 'gme', 'gtkui3', 'gtkui', 'hotkeys', 'lastfm', 'libretro', 'lyrics', 'm3u',
    'medialib', 'mms', 'mono2stereo', 'mp3', '    libmad', '    libmpg123', 'cocoaui-gtk3', 'cocoaui-gtk4',
    'cocoaui-windows', 'mpris', 'musepack', 'notify', 'nullout', 'opus', 'oss', 'pltbrowser', 'portaudio', 'psf',
    'pipewire', 'pulse','rgscanner', 'sc68',
    'shellexec', 'shellexecui', 'shn', 'sid', 'sndfile', 'soundtouch', 'stdio', 'supereq', 'tta', 'vfs_curl',
    'vfs_zip', 'vorbis', 'vtx', 'waveout', 'wavpack', 'wildmidi', 'wma']
