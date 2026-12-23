# The environment of the Linux GitHub workflows (.github/workflows/linux*.yml): Ubuntu 20.04, clang 18, Meson.
# Includes the x86_64 cross toolchain of the "x86_64 (AArch64 host)" workflows when built on aarch64.
#
#   docker build -t ddb-ci-focal tools/docker/ci-focal
#   docker run -d --init --name ddb-ci-focal -v "$PWD:$PWD:ro" ddb-ci-focal sleep infinity
FROM ubuntu:20.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get -qq update && apt-get install -y -qq \
    libc6-dev nasm libglib2.0-bin perl wget zip bzip2 xz-utils make pkg-config fakeroot gnupg lsb-release \
    software-properties-common ca-certificates openssh-client rsync libglib2.0-dev-bin git gettext bsdmainutils \
    python3 python3-pip

# clang 18 is needed by CocoaUI (the apt clang of 20.04 emits objc_msg_lookup_sender, see meson/check_objc_msgsend.m)
RUN wget -q https://apt.llvm.org/llvm.sh && chmod +x llvm.sh && ./llvm.sh 18 && rm llvm.sh \
    && update-alternatives --install /usr/bin/clang clang /usr/bin/clang-18 100 \
    && update-alternatives --install /usr/bin/clang++ clang++ /usr/bin/clang++-18 100

RUN pip3 install --quiet meson==1.9.1 ninja==1.11.1.4

RUN if [ "$(uname -m)" = "aarch64" ]; then \
        apt-get install -y -qq gcc-x86-64-linux-gnu g++-x86-64-linux-gnu binutils-x86-64-linux-gnu binutils-multiarch \
        && mkdir -p /usr/include/x86_64-linux-gnu/c++ \
        && for p in /usr/x86_64-linux-gnu/include/*; do \
             base=$(basename "$p"); [ "$base" = c++ ] && continue; \
             ln -s "$p" "/usr/include/x86_64-linux-gnu/$base"; \
           done \
        && ln -s /usr/x86_64-linux-gnu/include/c++/9/x86_64-linux-gnu /usr/include/x86_64-linux-gnu/c++/9 \
        && printf '#!/bin/sh\nexec clang --target=x86_64-linux-gnu "$@"\n' > /usr/local/bin/x86_64-linux-gnu-clang \
        && printf '#!/bin/sh\nexec clang++ --target=x86_64-linux-gnu "$@"\n' > /usr/local/bin/x86_64-linux-gnu-clang++ \
        && chmod +x /usr/local/bin/x86_64-linux-gnu-clang /usr/local/bin/x86_64-linux-gnu-clang++ ; \
    fi
