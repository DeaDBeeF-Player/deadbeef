#!/bin/bash
. build_data/VERSION
VERSION=$DDB_VERSION
ARCH=$(uname -m)
DESTDIR=$(pwd)/static/$ARCH/deadbeef-$VERSION make install
