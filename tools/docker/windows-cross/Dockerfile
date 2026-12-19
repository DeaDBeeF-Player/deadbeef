# The Windows cross build, as ci_scripts/build.sh sets it up: llvm-mingw, the MSYS2 packages of the dependencies and
# premake (for comparing with the old build). Runs natively on x86_64 and aarch64, the target is x86_64 Windows.
#
#   docker build -t ddb-windows-cross -f tools/docker/windows-cross/Dockerfile ci_scripts
#   docker run -d --name ddb-windows-cross ddb-windows-cross sleep infinity
#   tools/docker/sync.sh ddb-windows-cross
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV WINDOWS_CROSS_DIR=/opt/windows-cross

RUN apt-get -qq update && apt-get install -y -qq \
    wget xz-utils zstd unzip zip rsync python3 make nasm gettext pkgconf libglib2.0-bin libglib2.0-dev-bin git ca-certificates \
    meson ninja-build build-essential uuid-dev

# Versions as in ci_scripts/build.sh
ARG LLVM_MINGW_VERSION=20261202
ARG PREMAKE_VERSION=5.0.0-beta2

RUN name=llvm-mingw-$LLVM_MINGW_VERSION-ucrt-ubuntu-22.04-$(uname -m) \
    && mkdir -p $WINDOWS_CROSS_DIR/llvm-mingw \
    && wget -q https://github.com/mstorsjo/llvm-mingw/releases/download/$LLVM_MINGW_VERSION/$name.tar.xz -O /tmp/mingw.tar.xz \
    && tar xf /tmp/mingw.tar.xz -C $WINDOWS_CROSS_DIR/llvm-mingw --strip-components=1 \
    && rm /tmp/mingw.tar.xz

# premake has no binaries for every architecture
RUN wget -q https://github.com/premake/premake-core/releases/download/v$PREMAKE_VERSION/premake-$PREMAKE_VERSION-src.zip -O /tmp/premake.zip \
    && unzip -q /tmp/premake.zip -d /tmp/premake \
    && make -C /tmp/premake/premake-* -f Bootstrap.mak linux \
    && cp /tmp/premake/premake-*/bin/release/premake5 $WINDOWS_CROSS_DIR/premake5 \
    && rm -rf /tmp/premake /tmp/premake.zip

# The packages of ci_scripts/build.sh, and those of the plugins it leaves out (dbus, libcdio, libcddb)
COPY msys2_sysroot.py /tmp/
RUN python3 /tmp/msys2_sysroot.py $WINDOWS_CROSS_DIR/pkgcache $WINDOWS_CROSS_DIR/sysroot \
    libzip dlfcn jansson gtk3 gtk2 mpg123 flac curl portaudio faad2 wavpack libvorbis libogg opusfile opus \
    libsndfile libsamplerate ffmpeg libdispatch libblocksruntime-swift openssl dbus libcdio libcddb zlib
