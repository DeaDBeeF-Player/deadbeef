#!/bin/bash
# Run inside ddb-windows-cross: the CI build (ci_scripts/windows_build.sh) of the synced sources, incrementally.
#
#   tools/docker/sync.sh ddb-windows-cross && docker exec ddb-windows-cross bash /src/tools/docker/windows-cross/build.sh
#
# Arguments: release and/or debug (default: both).
set -e
cd /src
source ci_scripts/windows_cross_env.sh
exec ci_scripts/windows_build.sh "$@"
