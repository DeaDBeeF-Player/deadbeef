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

Get the sources with git, including the submodules:

```
git clone https://github.com/DeaDBeeF-Player/deadbeef.git
cd deadbeef
git submodule update --init
```

Then follow the instructions for your system:

* [Linux, BSD and similar](docs/BUILDING_LINUX.md)
* [Windows](docs/BUILDING_WINDOWS.md)
* [macOS](docs/BUILDING_MACOS.md)

### Building from the source tarball

The source tarball (`deadbeef-<version>.tar.bz2`) already contains the submodules, so git is not needed. The only one
left out is `osx/deps`, the prebuilt libraries for macOS.

* Linux, BSD and similar: the [instructions](docs/BUILDING_LINUX.md) are the same.
* Windows: the [instructions](docs/BUILDING_WINDOWS.md#compiling) have a different command for copying the sources.
* macOS: the tarball is not enough, use git.

## Licensing

DeaDBeeF core uses ZLIB license. See COPYING in each subdirectory for details.

## Supporting this project

[Please visit the support page](http://deadbeef.sourceforge.net/support.html)
