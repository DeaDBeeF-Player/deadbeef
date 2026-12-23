# The Windows cross build, as ci_scripts/build.sh sets it up: llvm-mingw and the MSYS2 packages of the dependencies.
# Runs natively on x86_64 and aarch64, the target is x86_64 Windows.
#
#   docker build -t ddb-windows-cross -f tools/docker/windows-cross/Dockerfile ci_scripts
#   docker run -d --init --name ddb-windows-cross ddb-windows-cross sleep infinity
#   tools/docker/sync.sh ddb-windows-cross
FROM ubuntu:24.04

ENV DEBIAN_FRONTEND=noninteractive
ENV WINDOWS_CROSS_DIR=/opt/windows-cross

RUN apt-get -qq update && apt-get install -y -qq \
    wget xz-utils zstd unzip zip rsync python3 nasm gettext pkgconf libglib2.0-bin libglib2.0-dev-bin git ca-certificates \
    meson ninja-build build-essential

# The versions and packages of ci_scripts/build.sh, from ci_scripts/windows_cross_packages.sh (bash arrays)
COPY windows_cross_packages.sh msys2_sysroot.py /tmp/

RUN bash -c '. /tmp/windows_cross_packages.sh \
    && name=llvm-mingw-$LLVM_MINGW_VERSION-ucrt-ubuntu-22.04-$(uname -m) \
    && mkdir -p $WINDOWS_CROSS_DIR/llvm-mingw \
    && wget -q https://github.com/mstorsjo/llvm-mingw/releases/download/$LLVM_MINGW_VERSION/$name.tar.xz -O /tmp/mingw.tar.xz \
    && tar xf /tmp/mingw.tar.xz -C $WINDOWS_CROSS_DIR/llvm-mingw --strip-components=1 \
    && rm /tmp/mingw.tar.xz'

# The packages of ci_scripts/build.sh, the GTK ones (the GTK UI, which the Windows package doesn't ship but which can
# still be built with -Dgtk3=enabled), and those of the plugins the CI leaves out (dbus, libcdio, libcddb)
RUN bash -c '. /tmp/windows_cross_packages.sh \
    && python3 /tmp/msys2_sysroot.py $WINDOWS_CROSS_DIR/pkgcache $WINDOWS_CROSS_DIR/sysroot \
    "${WINDOWS_MSYS2_PACKAGES[@]}" "${WINDOWS_MSYS2_GTK_PACKAGES[@]}" dbus libcdio libcddb zlib'

# FFmpeg is not in the image: ci_scripts/build.sh installs the prebuilt zip with ci_scripts/windows_ffmpeg.sh, which
# needs ffmpeg-dl/ddb-ffmpeg-windows-latest.zip in the source folder (the artifact of the ddb-ffmpeg-windows-build
# repository, extracted), or WINDOWS_FFMPEG_ZIP.
