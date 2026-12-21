#!/bin/bash
# Builds the Windows installers with Inno Setup, using wine to run the installer compiler.
# Run after ci_scripts/build.sh (BUILD_OS_NAME=windows), which produces bin/release and bin/debug.
# Inno Setup is installed in wine, see .github/workflows/windowsbuild.yml
set -e

ISCC="${ISCC:-C:\\Program Files (x86)\\Inno Setup 6\\ISCC.exe}"

echo "Making installer packages"
wine "$ISCC" /Obin /Qp tools/windows-installer/deadbeef.iss
wine "$ISCC" /DDEBUG /Obin /Qp tools/windows-installer/deadbeef.iss
