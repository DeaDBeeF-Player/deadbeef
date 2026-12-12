#!/bin/sh

set -e

docker build --platform linux/aarch64 --progress plain -t deadbeef-builder-player-clang-20.04-aarch64-x86_64 -f tools/docker/20.04-aarch64/Dockerfile-builder-x86_64 .
docker build --platform linux/aarch64 --progress plain -t deadbeef-clang-20.04-aarch64-x86_64 -f tools/docker/20.04-aarch64/Dockerfile-x86_64 .
mkdir -p docker-artifacts/x86_64-cross
docker run --platform linux/aarch64 --rm -v ${PWD}/docker-artifacts/x86_64-cross:/usr/src/deadbeef/portable/x86_64 deadbeef-clang-20.04-aarch64-x86_64
