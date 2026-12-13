#!/bin/bash
set -e

if [ -z "$SF_SSH_KEY" ]; then
    echo "SSH key is not available, upload cancelled"
    exit 0
fi

echo Installing SSH key...

# Never let the key reach the log: tracing off while the key is handled.
# The key is piped straight into ssh-agent (printf is a shell builtin, so it
# doesn't appear in any process arguments), is never written to disk, and is
# removed from the environment so that rsync/ssh/sftp don't inherit it.
set +x
eval "$(ssh-agent -s)" >/dev/null
trap 'ssh-agent -k >/dev/null 2>&1 || true' EXIT
printf '%s\n' "$SF_SSH_KEY" | ssh-add - >/dev/null 2>&1 || {
    echo "Failed to load SSH key into ssh-agent"
    exit 1
}
unset SF_SSH_KEY

SSHOPTS='-q -o StrictHostKeyChecking=no'
SSH="ssh $SSHOPTS"

. build_data/VERSION
VERSION=$DDB_VERSION

if [ -z $GITHUB_REF ]; then
    exit 1
fi

BRANCH_NAME=${GITHUB_REF#"refs/heads/"}
BRANCH_NAME=${BRANCH_NAME#"refs/tags/"}
echo "Ref: $GITHUB_REF"
echo "Branch/Tag: $BRANCH_NAME"

DEBUG=false

for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        DEBUG=true
        break
    fi
done

REMOTE_BASE="/home/frs/project/d/de/deadbeef/Builds/$BRANCH_NAME"
REMOTE_URL="waker,deadbeef@frs.sourceforge.net"

upload_files() {
    local local_glob=$1
    local subpath=$2

    local remote_full="$REMOTE_BASE/$subpath"
    rsync -e "$SSH" $local_glob "${REMOTE_URL}:$remote_full/"
}

create_dir() {
    local subpath=$1
    local full_path="$REMOTE_BASE/$subpath"

    # Split the path into components
    IFS='/' read -r -a dirs <<< "$full_path"

    # Build SFTP commands for each folder
    local sftp_cmds=""
    local path=""
    for d in "${dirs[@]}"; do
        # Skip empty components (from leading /)
        [ -z "$d" ] && continue
        path="$path/$d"
        sftp_cmds+="mkdir $path
"
    done
    sftp_cmds+="bye
"

    # Run SFTP with the commands
    sftp $SSHOPTS "$REMOTE_URL" <<< "$sftp_cmds"
}

set -x
case "$BUILD_OS_NAME" in
    linux)
        echo Uploading linux artifacts...
        create_dir linux

        HOST_ARCH="$(uname -m)"
        if [ -z "$BUILD_ARCH" ]; then
            case "$HOST_ARCH" in
                x86_64)
                    BUILD_ARCH="x86_64"
                    ;;
                aarch64|arm64)
                    BUILD_ARCH="aarch64"
                    ;;
                *)
                    echo "Unsupported architecture: $HOST_ARCH"
                    exit 1
                    ;;
            esac
        fi

        # Upload packages / source only for release build
        if [[ "$DEBUG" != "true" ]]; then
            if [[ "$BUILD_ARCH" == "x86_64" ]] ; then
                upload_files "deadbeef-*.tar.bz2" linux
            fi
            upload_files "package_out/$BUILD_ARCH/debian/*.deb" linux
            upload_files "package_out/$BUILD_ARCH/arch/*.pkg.tar.xz" linux
        fi
        # This will match the build tarballs and debug symbols
        upload_files "portable_out/build/*.tar.bz2" linux
    ;;
    osx)
        echo Uploading mac artifacts...
        create_dir macOS
        upload_files "osx/build/Release/deadbeef-$VERSION-macos-universal.zip" macOS
        upload_files "osx/build/Release/deadbeef-$VERSION-macos-dSYM.zip" macOS
    ;;
    windows)
        echo Uploading windows artifacts...
        create_dir windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64.zip" windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64_DEBUG.zip" windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64.exe" windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64_DEBUG.exe" windows
    ;;
esac
