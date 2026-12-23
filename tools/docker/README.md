# Building Linux DeaDBeeF in Docker

Two images, both Ubuntu 20.04:

- `ci-focal`: the environment of the Linux GitHub workflows (clang 18, Meson), for the static release builds. On
  aarch64 it also has the x86_64 cross toolchain.
- `system-focal`: `ci-focal` plus the distribution libraries (and libdispatch built from source), for builds against
  them. There is no GTK4 in 20.04.

Run these in the root of the repository:

```
git submodule update --init --recursive
docker build -t ddb-ci-focal tools/docker/ci-focal
docker build -t ddb-system-focal tools/docker/system-focal
docker run -d --init --name ddb-ci-focal -v "$PWD:$PWD:ro" ddb-ci-focal sleep infinity
docker run -d --init --name ddb-system-focal -v "$PWD:$PWD:ro" ddb-system-focal sleep infinity
```

`--init` makes Docker's small init process the first one of the container, which reaps finished processes: `sleep` does
not, and what the builds and tests leave behind (Xvfb, dbus, programs run in the background) piles up as `<defunct>`
until the container is restarted. A container made without it gets it when it is made again.

The repository is mounted read-only, so build in a copy of it inside the container.

## Release packages (ci-focal)

The static build needs the prebuilt libraries in `static-deps/`: unpack there the `ddb-static-deps-latest` artifact of
the `linuxbuild.yml` workflow of `DeaDBeeF-Player/deadbeef-staticdeps`. Then:

```
docker exec -it -w "$PWD" ddb-ci-focal bash
# in the container:
cp -r . /tmp/deadbeef && cd /tmp/deadbeef
BUILD_OS_NAME=linux ci_scripts/build.sh
meson test -C build/static-$(uname -m) --print-errorlogs
```

The results are the portable tarball in `portable_out/build/`, the deb and Arch packages in `package_out/`, and the
source tarball `deadbeef-<version>.tar.bz2`. `ci_scripts/build.sh --debug` makes a debug build, and only the portable
tarball. On aarch64, `BUILD_ARCH=x86_64` cross-builds for x86_64 (the tests are skipped then).

The source tarball step needs a git clone: in a git worktree `.git` points outside of the mounted folder.

## Build against the distribution libraries (system-focal)

```
docker exec -it -w "$PWD" ddb-system-focal bash
# in the container:
cp -r . /tmp/deadbeef && cd /tmp/deadbeef
CC=clang CXX=clang++ OBJC=clang meson setup /tmp/build
meson compile -C /tmp/build
meson test -C /tmp/build --print-errorlogs
meson install -C /tmp/build
```
