# Building DeaDBeeF for Windows

The Windows version (x86_64) is cross-compiled on Linux with Meson, using the llvm-mingw toolchain and the MSYS2
packages of the dependencies. The simplest way is the Docker image which has all of them, except for
[FFmpeg and curl](#ffmpeg-and-curl).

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

## FFmpeg and curl

Without them, everything is built except for the ffmpeg plugin and those which need the network (vfs_curl for internet
streams, and lastfm). To have them too, download the artifacts `ddb-ffmpeg-windows-latest.zip` and
`ddb-curl-windows-latest.zip` of the latest successful
[build of ddb-windows-deps](https://github.com/DeaDBeeF-Player/ddb-windows-deps/actions) (you have to be logged in to
GitHub). If a downloaded file contains another zip file, extract that one.

Install them in the container after the sources were copied, and before the first compilation:

```
docker exec ddb-windows-cross mkdir -p /tmp/deps
docker cp ddb-ffmpeg-windows-latest.zip ddb-windows-cross:/tmp/deps/
docker cp ddb-curl-windows-latest.zip ddb-windows-cross:/tmp/deps/
docker exec -w /src ddb-windows-cross bash -c \
    '. ci_scripts/windows_cross_env.sh && ci_scripts/windows_deps.sh /tmp/deps'
```

## User interface

The Windows version has CocoaUI. The GTK UI, and the plugins which need it, are not built.
