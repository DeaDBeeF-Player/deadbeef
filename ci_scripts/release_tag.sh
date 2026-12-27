# Sourced by build.sh and upload.sh, after build_data/VERSION. See docs/RELEASING.md
#
# Sets RC_NUMBER: 2 when the tag 1.11.0-RC2 is built, empty for everything else. The version file must already have the
# final version then, because the release is made of the files of the last release candidate.

RC_NUMBER=
if [[ "$GITHUB_REF" =~ ^refs/tags/([0-9]+\.[0-9]+\.[0-9]+)-RC([1-9][0-9]*)$ ]]; then
    if [ "${BASH_REMATCH[1]}" != "$DDB_VERSION" ]; then
        echo "The tag ${GITHUB_REF#refs/tags/} needs the version ${BASH_REMATCH[1]} in build_data/VERSION, not $DDB_VERSION"
        exit 1
    fi
    RC_NUMBER=${BASH_REMATCH[2]}
elif [[ "$GITHUB_REF" == refs/tags/*-[Rr][Cc]* ]]; then
    echo "Not a valid tag of a release candidate: ${GITHUB_REF#refs/tags/} (expected for example 1.11.0-RC1)"
    exit 1
fi
