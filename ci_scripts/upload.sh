#!/bin/bash
# Uploads the packages made by build.sh to SourceForge, into the folder of the branch or tag.
# The files of a release candidate (the tag 1.11.0-RC2) get "-RC2" at the end of their names, and a list of checksums
# which promote_rc.sh needs. See docs/RELEASING.md
set -e

if [ -z "$SF_SSH_KEY" ]; then
    echo "SSH key is not available, upload cancelled"
    exit 0
fi

. build_data/VERSION
VERSION=$DDB_VERSION
. ci_scripts/release_tag.sh

if [ -z $GITHUB_REF ]; then
    exit 1
fi

BRANCH_NAME=${GITHUB_REF#"refs/heads/"}
BRANCH_NAME=${BRANCH_NAME#"refs/tags/"}
echo "Ref: $GITHUB_REF"
echo "Branch/Tag: $BRANCH_NAME"

if [[ "$BRANCH_NAME" =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "Builds/$BRANCH_NAME is for the release, which is only made by promote_rc.sh, upload cancelled"
    exit 0
fi

. ci_scripts/sourceforge.sh

DEBUG=false

for arg in "$@"; do
    if [[ "$arg" == "--debug" ]]; then
        DEBUG=true
        break
    fi
done

REMOTE_BASE="$REMOTE_BUILDS/$BRANCH_NAME"

if [ -n "$RC_NUMBER" ]; then
    RC_DIR=$(mktemp -d)
    echo "# commit $GITHUB_SHA" > "$RC_DIR/checksums"
fi

# deadbeef-1.11.0.tar.bz2 -> deadbeef-1.11.0-RC2.tar.bz2
rc_name() {
    local name=$1
    local ext
    for ext in .tar.bz2 .pkg.tar.xz .deb .zip .exe; do
        if [[ "$name" == *"$ext" ]]; then
            echo "${name%"$ext"}-RC$RC_NUMBER$ext"
            return
        fi
    done
    echo "Unexpected type of file: $name" >&2
    return 1
}

checksum() {
    # macOS may not have sha256sum
    if command -v sha256sum >/dev/null; then
        sha256sum "$1"
    else
        shasum -a 256 "$1"
    fi
}

upload_files() {
    local local_glob=$1
    local subpath=$2

    local remote_full="$REMOTE_BASE/$subpath"
    if [ -n "$RC_NUMBER" ]; then
        local file
        local name
        for file in $local_glob; do
            name=$(rc_name "$(basename "$file")")
            cp "$file" "$RC_DIR/$name"
            (cd "$RC_DIR" && checksum "$name") >> "$RC_DIR/checksums"
            # --ignore-times: never skip a file which looks the same, when a build is repeated
            rsync --ignore-times -e "$SSH" "$RC_DIR/$name" "${REMOTE_URL}:$remote_full/"
            rm "$RC_DIR/$name"
        done
    else
        rsync -e "$SSH" $local_glob "${REMOTE_URL}:$remote_full/"
    fi
}

# The last upload of a release candidate: only a complete build has its list
upload_checksums() {
    local build=$1
    local subpath=$2

    if [ -n "$RC_NUMBER" ]; then
        rsync --ignore-times -e "$SSH" "$RC_DIR/checksums" "${REMOTE_URL}:$REMOTE_BASE/$subpath/SHA256SUMS-$build"
    fi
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
        if [[ "$DEBUG" == "true" ]]; then
            upload_checksums "linux-$BUILD_ARCH-debug" linux
        else
            upload_checksums "linux-$BUILD_ARCH" linux
        fi
    ;;
    osx)
        echo Uploading mac artifacts...
        create_dir macOS
        upload_files "osx/build/Release/deadbeef-$VERSION-macos-universal.zip" macOS
        upload_files "osx/build/Release/deadbeef-$VERSION-macos-dSYM.zip" macOS
        upload_checksums macos macOS
    ;;
    windows)
        echo Uploading windows artifacts...
        create_dir windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64.zip" windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64_DEBUG.zip" windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64.exe" windows
        upload_files "bin/deadbeef-$VERSION-windows-x86_64_DEBUG.exe" windows
        upload_checksums windows windows
    ;;
esac
