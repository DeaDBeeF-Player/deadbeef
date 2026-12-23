# Build against the distribution's libraries (not static-deps), with every optional feature Ubuntu 20.04 can provide.
# 20.04 is the CI host. It has no GTK4, and no libdispatch package (built from source here).
#
#   docker build -t ddb-ci-focal tools/docker/ci-focal
#   docker build -t ddb-system-focal tools/docker/system-focal
#   docker run -d --init --name ddb-system-focal -v "$PWD:$PWD:ro" ddb-system-focal sleep infinity
FROM ddb-ci-focal

RUN apt-get -qq update && apt-get install -y -qq \
    libblocksruntime-dev \
    libgtk2.0-dev libgtk-3-dev libjansson-dev \
    libasound2-dev libpulse-dev libdbus-1-dev libx11-dev \
    libcurl4-openssl-dev libzip-dev zlib1g-dev \
    libmad0-dev libmpg123-dev libvorbis-dev libogg-dev libopus-dev libopusfile-dev libflac-dev libwavpack-dev \
    libsndfile1-dev libcdio-dev libcdio-paranoia-dev libcddb2-dev libfaad-dev libsamplerate0-dev \
    libavcodec-dev libavformat-dev libavutil-dev

# libdispatch requires a newer CMake than 20.04 has
RUN pip3 install --quiet cmake==3.31.6 \
    && git clone --depth 1 https://github.com/apple/swift-corelibs-libdispatch.git /tmp/libdispatch \
    && CC=clang CXX=clang++ cmake -S /tmp/libdispatch -B /tmp/libdispatch/build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr/local \
    && ninja -C /tmp/libdispatch/build install \
    && ldconfig \
    && rm -rf /tmp/libdispatch
