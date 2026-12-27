# Sourced by the scripts which access the files on SourceForge. Loads the key from SF_SSH_KEY into an ssh-agent, which
# ends together with the script, and sets SSHOPTS, SSH, REMOTE_URL and REMOTE_BUILDS.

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

# SF_REMOTE_URL: another server, to test the scripts
REMOTE_URL="${SF_REMOTE_URL:-waker,deadbeef@frs.sourceforge.net}"
REMOTE_BUILDS="/home/frs/project/d/de/deadbeef/Builds"
