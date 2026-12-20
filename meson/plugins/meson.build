# How every plugin is declared:
# no "lib" prefix, no version (SONAME = file name), installed to $libdir/deadbeef (plugins/ on Windows), only
# <file name>_load exported.
#
#   shared_library('mp3', sources,
#       kwargs: plugin_kwargs,
#       c_args: ['-std=c99'],
#       dependencies: [plugin_export['mp3'], deps['mad'], deps['m']])
#
# plugin_export['<file name>'] adds the linker version script (on Windows the .def file, and platform_dep); every plugin
# needs it in its dependencies.

plugin_kwargs = {
    'name_prefix': '',
    'name_suffix': is_windows ? 'dll' : 'so',
    'install': true,
    'install_dir': ddb_plugindir,
}

# File names of all plugins (without ".so")
plugin_names = [
    'aac', 'adplug', 'alac', 'alsa', 'artwork', 'cdda', 'converter', 'converter_gtk2', 'converter_gtk3', 'coreaudio',
    'dca', 'ddb_dsp_libretro', 'ddb_dumb', 'ddb_gui_GTK2', 'ddb_gui_GTK3', 'ddb_gui_cocoaui_GTK3',
    'ddb_gui_cocoaui_GTK4', 'ddb_gui_cocoaui_windows', 'ddb_mono2stereo', 'ddb_out_pw', 'ddb_shn', 'ddb_soundtouch',
    'dsp_libsrc', 'ffap', 'ffmpeg', 'flac', 'gme', 'hotkeys', 'in_sc68', 'lastfm', 'lyrics_gtk2', 'lyrics_gtk3', 'm3u',
    'medialib', 'mms', 'mp3', 'mpris', 'musepack', 'notify', 'nullout', 'opus', 'oss', 'pltbrowser_gtk2', 'pltbrowser_gtk3',
    'portaudio', 'psf', 'pulse', 'rg_scanner', 'shellexec', 'shellexecui_gtk2', 'shellexecui_gtk3', 'sid', 'sndfile',
    'supereq', 'tta', 'vfs_curl', 'vfs_zip', 'vorbis', 'vtx', 'waveout', 'wavpack', 'wildmidi', 'wma',
]

# The C++ library of a plugin in static builds: there C++ is compiled and linked with apgcc, which doesn't add it.
# A C++ plugin which is to be linked to it has this in its dependencies (not all are: see sid and ddb_dsp_libretro).
plugin_cpp_dep = declare_dependency(
    link_args: staticlink and host_machine.system() == 'linux' ? ['-lstdc++'] : [])

plugin_export = {}
foreach name : plugin_names
    if is_windows
        # lld takes a .def file as an input
        configure_file(input: 'plugin.def.in', output: name + '.def', configuration: {'NAME': name})
        plugin_export += {name: declare_dependency(link_args: meson.current_build_dir() / name + '.def',
            dependencies: platform_dep)}
    else
        configure_file(input: 'plugin.map.in', output: name + '.map', configuration: {'NAME': name})
        plugin_export += {name: declare_dependency(
            link_args: '-Wl,--version-script=' + meson.current_build_dir() / name + '.map')}
    endif
endforeach
