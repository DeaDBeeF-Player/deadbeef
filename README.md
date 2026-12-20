## About

DeaDBeeF is a multiple-platform music player for desktop operating systems.

[The Official Website](http://deadbeef.sf.net).

If you wish to chat with developers, join us on [Discord](https://discord.gg/GTVvgSqZrr).

## Download official releases

[Downloads Page](https://deadbeef.sourceforge.io/download.html)

## Download nightly (development) builds

[![Linux Build Status](https://github.com/DeaDBeeF-Player/deadbeef/actions/workflows/linuxbuild.yml/badge.svg)](https://github.com/DeaDBeeF-Player/deadbeef/actions/workflows/linuxbuild.yml)
[![Windows Build Status](https://github.com/DeaDBeeF-Player/deadbeef/actions/workflows/windowsbuild.yml/badge.svg)](https://github.com/DeaDBeeF-Player/deadbeef/actions/workflows/windowsbuild.yml)
[![macOS Build Status](https://github.com/DeaDBeeF-Player/deadbeef/actions/workflows/macbuild.yml/badge.svg)](https://github.com/DeaDBeeF-Player/deadbeef/actions/workflows/macbuild.yml)

[Nightly GNU/Linux Builds](https://sourceforge.net/projects/deadbeef/files/Builds/master/linux/)

[Nightly Windows Builds](https://sourceforge.net/projects/deadbeef/files/Builds/master/windows/)

[Nightly macOS Builds](https://sourceforge.net/projects/deadbeef/files/Builds/master/macOS/)


## Building DeaDBeeF from source

### Linux, BSD and similar (GTK/*NIX version)

The overall process is simple, but it's hard to figure out the dependencies.

Please consult the [README file](README) in the same folder for more details,
or visit the [wiki page](https://github.com/DeaDBeeF-Player/deadbeef/wiki/Detailed-Build-Instructions)

If you have the dependencies - follow these simple steps:

* Install Git, Clang toolchain, Meson (0.61 or newer) and Ninja
* Remember to get submodules: `git submodule update --init`
* Install dependencies
* Run `CC=clang CXX=clang++ OBJC=clang meson setup build`, followed with `meson compile -C build` and `sudo meson install -C build`.
* The build options are described in the [README file](README) and in `meson_options.txt`.

### macOS

* Install Xcode. The latest one is the best, but older versions will usually keep working for a year or two.
* Run `sudo xcode-select --install` - This will configure git and command line build tools
* Clone the deadbeef git repository
* Remember to get submodules: ```git submodule update --init```

#### Command line

* Run ```xcodebuild -project osx/deadbeef.xcodeproj -target DeaDBeeF -configuration Release```
* The output will be located here: ```osx/build/Release/DeaDBeeF.app```

#### Xcode UI

* Open the `osx/deadbeef.xcodeproj` in Xcode, and build/run from there

### Windows

The Windows version (x86_64) is cross-compiled on Linux with Meson, using the llvm-mingw toolchain and the MSYS2 packages of the dependencies. The simplest way is the Docker image which has all of them.

#### Compiling

* Clone the deadbeef git repository on the host, and get the submodules: `git submodule update --init`
* Build the image, start a container, copy the sources into it, and compile:
```
docker build -t ddb-windows-cross -f tools/docker/windows-cross/Dockerfile ci_scripts
docker run -d --name ddb-windows-cross ddb-windows-cross sleep infinity
tools/docker/sync.sh ddb-windows-cross
docker exec ddb-windows-cross bash /src/tools/docker/windows-cross/build.sh
```
* The results are in the container, in `/src/bin/release` and `/src/bin/debug` (with a console). Copy them out with `docker cp ddb-windows-cross:/src/bin .`
* The zip packages and installers are made by `BUILD_OS_NAME=windows ci_scripts/build.sh`, as in [the Windows workflow](.github/workflows/windowsbuild.yml), which lists the needed tools.

#### Other notes

* GTK3 uses [Windows-10](https://github.com/B00merang-Project/Windows-10) theme and [Windows-10-Icons](https://github.com/B00merang-Artwork/Windows-10) by default. The release packages include them; in your own build they must be manually placed in the `share/icons` and `share/themes`. A different theme can be specified by editing the `etc/gtk-3.0/settings.ini` file.

## Supporting this project

[Please visit the support page](http://deadbeef.sourceforge.net/support.html)
