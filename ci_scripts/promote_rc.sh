#!/bin/bash
# Makes a release of a release candidate, without building anything: the files of Builds/1.11.0-RC2 on SourceForge are
# checked, renamed and copied to Builds/1.11.0, and the tag 1.11.0 is put on the commit of 1.11.0-RC2.
# Run by .github/workflows/promote-rc.yml, from the root of a git checkout. See docs/RELEASING.md
#
#   RC_TAG=1.11.0-RC2[DRY_RUN=true] SF_SSH_KEY=... ci_scripts/promote_rc.sh
#
# DRY_RUN=true: only the checks, nothing is published.
#
# The release appears at once and complete: it's uploaded to Builds/1.11.0-upload, and renamed as the last step. When
# the script fails before that, it can simply be run again.
set -e

fail() {
    echo "ERROR: $*" >&2
    exit 1
}

if ! [[ "$RC_TAG" =~ ^([0-9]+\.[0-9]+\.[0-9]+)-RC([1-9][0-9]*)$ ]]; then
    fail "RC_TAG must be like 1.11.0-RC2, not '$RC_TAG'"
fi
VERSION=${BASH_REMATCH[1]}
RC_NUMBER=${BASH_REMATCH[2]}
[ -n "$SF_SSH_KEY" ] || fail "SF_SSH_KEY is not set"

echo "== The tags"
git fetch --quiet --depth=1 origin "+refs/tags/$RC_TAG:refs/tags/$RC_TAG" || fail "There is no tag $RC_TAG"
COMMIT=$(git rev-parse "refs/tags/$RC_TAG^{commit}")
TAG_VERSION=$(git show "$COMMIT:build_data/VERSION")
[ "$TAG_VERSION" = "DDB_VERSION=$VERSION" ] || fail "build_data/VERSION of $RC_TAG has $TAG_VERSION"
# The last line is the commit, also for an annotated tag
RELEASED_COMMIT=$(git ls-remote origin "refs/tags/$VERSION" "refs/tags/$VERSION^{}" | tail -n 1 | cut -f 1)
if [ -n "$RELEASED_COMMIT" ] && [ "$RELEASED_COMMIT" != "$COMMIT" ]; then
    fail "The tag $VERSION exists already, on another commit: $RELEASED_COMMIT"
fi
echo "$RC_TAG is $COMMIT"

. ci_scripts/sourceforge.sh

REMOTE_RELEASE="$REMOTE_BUILDS/$VERSION"
REMOTE_UPLOAD="$REMOTE_BUILDS/$VERSION-upload"

echo "== The folders on SourceForge"
FOLDERS=$(sftp $SSHOPTS -b - "$REMOTE_URL" <<< "cd $REMOTE_BUILDS
ls -1") || fail "Can't read $REMOTE_BUILDS"
if grep -qx "$VERSION *" <<< "$FOLDERS"; then
    fail "Builds/$VERSION exists already"
fi
grep -qx "$RC_TAG *" <<< "$FOLDERS" || fail "There is no Builds/$RC_TAG"

echo "== Downloading Builds/$RC_TAG"
WORK=$(mktemp -d)
mkdir "$WORK/rc" "$WORK/release"
rsync -r -e "$SSH" "$REMOTE_URL:$REMOTE_BUILDS/$RC_TAG/" "$WORK/rc/"

echo "== Checking the files"
for list in linux/SHA256SUMS-linux-x86_64 linux/SHA256SUMS-linux-x86_64-debug linux/SHA256SUMS-linux-aarch64 \
    macOS/SHA256SUMS-macos windows/SHA256SUMS-windows; do
    folder=$(dirname "$list")
    [ -f "$WORK/rc/$list" ] || fail "$list is missing: that build has failed, or is not finished"
    [ "$(head -n 1 "$WORK/rc/$list")" = "# commit $COMMIT" ] || fail "$list is of another commit than $RC_TAG"
    (cd "$WORK/rc/$folder" && sha256sum --check --strict "$(basename "$list")") || fail "The files of $list are damaged"
    mkdir -p "$WORK/release/$folder"
    while read -r sum name; do
        [ "$sum" != "#" ] || continue
        # deadbeef-1.11.0-RC2.tar.bz2 -> deadbeef-1.11.0.tar.bz2
        mv "$WORK/rc/$folder/$name" "$WORK/release/$folder/${name/-RC$RC_NUMBER./.}"
    done < "$WORK/rc/$list"
    rm "$WORK/rc/$list"
done
REST=$(cd "$WORK/rc" && find . -type f)
[ -z "$REST" ] || fail "Unexpected files in Builds/$RC_TAG: $REST"

# All files of a release. The packages have the number of the release candidate as their revision.
PACKAGE=$VERSION-$RC_NUMBER
sort > "$WORK/expected" <<EOF
linux/deadbeef-$VERSION.tar.bz2
linux/deadbeef-static_${PACKAGE}_x86_64.tar.bz2
linux/deadbeef-static_${PACKAGE}_aarch64.tar.bz2
linux/deadbeef-static-debug_${PACKAGE}_x86_64.tar.bz2
linux/deadbeef-static_${PACKAGE}_amd64.deb
linux/deadbeef-static_${PACKAGE}_arm64.deb
linux/deadbeef-static-$PACKAGE-x86_64.pkg.tar.xz
linux/deadbeef-static-$PACKAGE-aarch64.pkg.tar.xz
macOS/deadbeef-$VERSION-macos-universal.zip
macOS/deadbeef-$VERSION-macos-dSYM.zip
windows/deadbeef-$VERSION-windows-x86_64.zip
windows/deadbeef-$VERSION-windows-x86_64.exe
windows/deadbeef-$VERSION-windows-x86_64_DEBUG.zip
windows/deadbeef-$VERSION-windows-x86_64_DEBUG.exe
EOF
(cd "$WORK/release" && find . -type f | sed 's|^\./||' | sort) > "$WORK/actual"
diff "$WORK/expected" "$WORK/actual" || fail "Not the files of a release (< is missing, > is unexpected)"

echo "== The release $VERSION, made of $RC_TAG"
(cd "$WORK/release" && xargs sha256sum < "$WORK/actual")

if [ "$DRY_RUN" = true ]; then
    echo "All checks have passed. Dry run: nothing was published."
    exit 0
fi

echo "== Uploading to Builds/$VERSION-upload"
rsync -r --checksum --delete -e "$SSH" "$WORK/release/" "$REMOTE_URL:$REMOTE_UPLOAD/"
DIFFERENCES=$(rsync -r --checksum --dry-run --itemize-changes --delete -e "$SSH" "$WORK/release/" "$REMOTE_URL:$REMOTE_UPLOAD/")
[ -z "$DIFFERENCES" ] || fail "The uploaded files are different: $DIFFERENCES"

echo "== Tagging $COMMIT as $VERSION"
if [ -z "$RELEASED_COMMIT" ]; then
    git push origin "$COMMIT:refs/tags/$VERSION" || fail "Can't push the tag. Push it by hand, then run this again:
git push origin $COMMIT:refs/tags/$VERSION"
fi

echo "== Publishing Builds/$VERSION"
sftp $SSHOPTS -b - "$REMOTE_URL" <<< "rename $REMOTE_UPLOAD $REMOTE_RELEASE"
echo "Published: https://sourceforge.net/projects/deadbeef/files/Builds/$VERSION/"
