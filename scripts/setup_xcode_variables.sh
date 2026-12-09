#!/bin/bash
set -e
if [[ -z "$SRCROOT" ]]; then
    echo "ERROR: SRCROOT is not defined"
    exit 1
fi
XCCONFIG="${SRCROOT}/../build_data/BuildParameters.xcconfig"

BUILD_NUMBER=$(<"$SRCROOT/../build_data/BUILD_NUMBER")
GIT_REVISION=$(git rev-parse --short HEAD)

echo '#include "VERSION"' > "$XCCONFIG"
echo 'MARKETING_VERSION = $(DDB_VERSION)' >> "$XCCONFIG"
echo "BUILD_NUMBER = $BUILD_NUMBER" >> "$XCCONFIG"
echo "GIT_REVISION = $GIT_REVISION" >> "$XCCONFIG"
echo 'SHORT_VERSION = $BUILD_NUMBER-$GIT_REVISION' >> "$XCCONFIG"
