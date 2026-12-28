# Building DeaDBeeF on Linux, BSD and similar

The overall process is simple, but it's hard to figure out the dependencies. The
[wiki page](https://github.com/DeaDBeeF-Player/deadbeef/wiki/Detailed-Build-Instructions) has more details.

Run the commands in the root folder of the sources. [README.md](../README.md#building-deadbeef-from-source) describes how to get them. The
source tarball has everything that is needed here; a git checkout needs the submodules:

```
git submodule update --init
```

## Build dependencies

This is the bare minimum. Usually you also need to install the [runtime dependencies](#runtime-dependencies), with their
development packages, before building.

* Clang. GCC is not supported
* libdispatch, with its BlocksRuntime, see [below](#libdispatch)
* Meson 0.61 or newer, and Ninja. If your distribution has an older Meson: `pip3 install meson ninja`
* Python 3
* pkg-config
* gettext: its tools make the translation files, the library is not used. If you don't need translations, use the
  `-Dnls=false` option
* NASM: required to build assembly portions of the ffap plugin on x86 and x86_64

### libdispatch

Some distributions don't have a package of libdispatch, for example Ubuntu 24.04. Then build it from source, outside of
the DeaDBeeF folder. This needs CMake, and also installs BlocksRuntime:

```
git clone --depth 1 https://github.com/swiftlang/swift-corelibs-libdispatch.git
cd swift-corelibs-libdispatch
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DCMAKE_INSTALL_PREFIX=/usr/local -DENABLE_TESTING=OFF -DENABLE_SWIFT=OFF
cmake --build build
sudo cmake --install build
sudo ldconfig
```

## Compiling

```
CC=clang CXX=clang++ OBJC=clang meson setup build --prefix=/usr
meson compile -C build
sudo meson install -C build
```

* `build` is the build folder; it can have any name. The compiler variables are only needed by `meson setup`.
* The default prefix is `/usr/local`.
* `meson setup` ends with a "Plugin Summary". Make sure all desired plugins have "YES" status there. If not, install the
  missing dependencies, and run `meson setup --reconfigure build`. This is especially important for GTKUI, and the ALSA
  or OSS plugins. Otherwise you won't get GUI and/or sound output.
* `sudo ninja -C build uninstall` removes the installed files.

## Build options

Options are passed to `meson setup` as `-Dname=value`, and can be changed later with
`meson configure build -Dname=value`. `meson configure build` lists them all, see also `meson_options.txt`.

* Plugins and features are `auto` by default (built when the dependencies are found), and can be set to `enabled` (a
  missing dependency is an error) or `disabled`. For example: `-Dgtk2=disabled -Dvfs_curl=enabled`
* `-Dnls=false` builds without localization, gettext is not needed then.
* CocoaUI is built like the other plugins when its dependencies are found: GTK 3.24, jansson, libcurl, zlib, and clang 18
  or newer, also for Objective-C (`OBJC=clang`), on x86_64 or aarch64. It is the default user interface then;
  `-Ddefault_gui_plugin=GTK3` makes it GTKUI, and `-Dcocoaui_gtk3=disabled` leaves CocoaUI out. The GTK4 version is
  disabled by default: `-Dcocoaui_gtk4=enabled`.

## Other commands

* Build a single plugin: `meson compile -C build mp3` (the plugin's file name without ".so", e.g. `ddb_gui_GTK3`).
* After source files were added or removed: `meson setup --reconfigure build`
* Run the unit tests (needs the `external/googletest` submodule, libmad, libmpg123, libcurl, libzip, zlib and jansson):
  `meson test -C build --print-errorlogs`

## Runtime dependencies

Many of the dependencies listed here are optional, which means DeaDBeeF will build and run without them, but to make it
useful you'd probably need at least a GTK UI plugin and some audio codecs. The actual package names for your Linux
distribution may vary.

| Dependency | Needed for |
|---|---|
| libdispatch, with BlocksRuntime | everything, this one is mandatory |
| gtk+-2.0 >= 2.16 (+ gthread, + glib) | GTK+ 2.0 user interface |
| gtk+-3.0 >= 3.10 (+ gthread, + glib) | GTK+ 3.0 user interface |
| gtk+-3.0 >= 3.24, jansson, libcurl, zlib | CocoaUI |
| jansson | mandatory for both GTK2 and GTK3 UIs, used for loading the column configuration; also required for downloading album art (`-Dartwork_network`) |
| xlib | global hotkeys and GTKUI |
| alsa-lib | ALSA output plugin |
| pulseaudio | PulseAudio output plugin |
| libmad, libmpg123 | mp3 plugin, see the note below |
| libFLAC | flac plugin |
| libvorbis and libogg | Ogg Vorbis plugin, and Ogg container metadata in other formats, such as OggFlac |
| wavpack | wavpack plugin |
| faad2 | AAC plugin |
| libsndfile | sndfile plugin |
| ffmpeg | ffmpeg plugin |
| libcdio + libcddb | CD audio plugin |
| zlib | Audio Overload plugin (psf, psf2, etc), GME (for vgz) |
| libsamplerate | dsp_libsrc plugin (resampler) |
| libcurl >= 7.10 | last.fm, vfs_curl (shoutcast/icecast) and artwork plugins |
| libzip | vfs_zip plugin |
| dbus | notification daemon support (OSD current song notifications) |

The mp3 plugin supports libmad and libmpg123 at the same time, and the user can choose between them in the plugin's
settings. At least one of them is required, but having both is preferred.
