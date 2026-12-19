#!/bin/bash
# Copies the sources of this working tree into a running container, for building there without a mount or a fresh copy:
# only new and changed files are transferred, and files removed here since the last run are removed there.
# Sent are the tracked files (submodules included) and the new files which git doesn't ignore.
# The container needs rsync.
#
#   tools/docker/sync.sh CONTAINER [FOLDER_IN_CONTAINER]    (default folder: /src)

set -euo pipefail

if [ $# -lt 1 ]; then
    echo "usage: $0 CONTAINER [FOLDER_IN_CONTAINER]" >&2
    exit 1
fi
container=$1
dest=${2:-/src}

cd "$(dirname "$0")/../.."

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

{
    git ls-files --recurse-submodules
    git ls-files --others --exclude-standard
} | while IFS= read -r file; do
    # skips deleted files and the folders of submodules which are not checked out
    if [ -f "$file" ] || [ -L "$file" ]; then
        printf '%s\n' "$file"
    fi
done | LC_ALL=C sort -u > "$tmp/new"

docker exec "$container" sh -c "mkdir -p '$dest' && cat '$dest/.sync-files' 2>/dev/null || true" > "$tmp/old"
LC_ALL=C comm -23 "$tmp/old" "$tmp/new" > "$tmp/removed"
if [ -s "$tmp/removed" ]; then
    docker exec -i "$container" sh -c "cd '$dest' && tr '\n' '\0' | xargs -0 rm -f --" < "$tmp/removed"
fi

# not -a: the files belong to the user of the container
rsync -rlpt -e 'docker exec -i' --files-from="$tmp/new" --out-format='%n' . "$container:$dest/"
docker exec -i "$container" sh -c "cat > '$dest/.sync-files'" < "$tmp/new"
