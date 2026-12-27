# Building DeaDBeeF for Windows

The Windows version (x86_64) is cross-compiled on Linux with Meson, using the llvm-mingw toolchain and the MSYS2
packages of the dependencies. The simplest way is the Docker image which has all of them, except for
[FFmpeg](#ffmpeg).

Run the commands in the root folder of the sources. [README.md](../README.md#building-deadbeef-from-source) describes how to get them.

## Compiling

Build the image, and start a container:

```
docker build -t ddb-windows-cross -f tools/docker/windows-cross/Dockerfile ci_scripts
docker run -d --init --name ddb-windows-cross ddb-windows-cross sleep infinity
```

Copy the sources into the container. From a git checkout with its submodules (`git submodule update --init`), this
copies only new and changed files:

```
tools/docker/sync.sh ddb-windows-cross
```

`sync.sh` needs git. From the source tarball, copy everything instead:

```
docker cp . ddb-windows-cross:/src
```

Compile:

```
docker exec ddb-windows-cross bash /src/tools/docker/windows-cross/build.sh
```

* The results are in the container, in `/src/bin/release` and `/src/bin/debug` (with a console). Copy them out with
  `docker cp ddb-windows-cross:/src/bin .`
* After a change of the sources, copy and compile again. Only what has changed is compiled.
* The zip packages and installers are made by `BUILD_OS_NAME=windows ci_scripts/build.sh`, as in
  [the Windows workflow](../.github/workflows/windowsbuild.yml), which lists the needed tools.

## FFmpeg

Without FFmpeg, everything is built except for the ffmpeg plugin. To have it too, download the artifact
`ddb-ffmpeg-windows-latest.zip` of the latest successful
[build of ddb-ffmpeg-windows-build](https://github.com/DeaDBeeF-Player/ddb-ffmpeg-windows-build/actions) (you have to be
logged in to GitHub). If the downloaded file contains another zip file, extract that one.

Install it in the container after the sources were copied, and before the first compilation:

```
docker cp ddb-ffmpeg-windows-latest.zip ddb-windows-cross:/tmp/
docker exec -w /src ddb-windows-cross bash -c \
    '. ci_scripts/windows_cross_env.sh && ci_scripts/windows_ffmpeg.sh /tmp/ddb-ffmpeg-windows-latest.zip'
```

## User interface

The Windows version has CocoaUI. The GTK UI, and the plugins which need it, are not built.
