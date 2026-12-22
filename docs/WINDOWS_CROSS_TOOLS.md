# Windows cross-build, Wine and the shared test queue: the `ddb-windows-cross` repository

The tools that are not part of the DeaDBeeF build itself live in a separate repository, a sibling of this checkout:
`../ddb-windows-cross` (no remote yet; a local git repository). It holds the **test queue** for several workers (people or
agents) that share one test tree, and helpers to build the Windows version with the cross toolchain and to run it under
Wine in a sandboxed prefix. It is not specific to DeaDBeeF: everything project-specific is in its `config.sh`
(`config.example.sh` is the DeaDBeeF/ApeKitten setup).

The CI and build scripts used by the Windows build stay in this repository (`ci_scripts/windows_*.sh`,
`scripts/setup_windows_cross.sh`, `scripts/windows_postbuild.sh`; see [ARCHITECTURE.md](ARCHITECTURE.md)); the helpers only
wrap them with the right environment.

Agents: read `../ddb-windows-cross/AGENTS.md` first. The rules for working with workers, batches and the queue are in
[AGENT_WORKFLOW.md](AGENT_WORKFLOW.md).

## Setup (once)

```
cd ../ddb-windows-cross
cp config.example.sh config.sh        # git-ignored
```

Set `DDB_WC_TREE` to the test tree (a checkout of this repository, with `external/ApeKitten` as its submodule; nobody edits
it by hand while the queue runs) and check the platform hooks in the file (`tq_run_win`, `tq_run_gtk3`, `tq_run_gtk4`,
`tq_sync`). The queue's data (jobs, results, logs) goes to `../ddb-windows-cross-data/testq`, outside every checkout.

Then `testq/start.sh` and `testq/status.sh`. Complete reference: `../ddb-windows-cross/docs/TESTQ.md` (concepts, every
command, exit codes, troubleshooting, how to reuse it for another project) and `docs/CONFIG.md` (all settings and hooks).

## The test queue, in short

All workers use the same tree, containers and Wine setup; one daemon runs the jobs **one at a time, oldest first**. A worker
works in its own git worktrees and never runs make, docker or wine for tests itself.

```
# from the worker's worktree: send its commits + uncommitted changes, run the scope, wait for the result
ID=$(../ddb-windows-cross/testq/submit.sh --worker myname --ddb DDBDIR --ak AKDIR \
        --win SUITES[:ONLY] --gtk3 SUITES[:ONLY] --gtk4 SUITES[:ONLY] --kind tests --note "what is tested")
../ddb-windows-cross/testq/wait.sh "$ID" --timeout 1800     # prints result.txt; exit 0 PASS, 1 FAIL, 2 timeout, 3 ERROR
```

| Command | What it does |
|---|---|
| `testq/submit.sh` | queues a job; `--kind tests` (named platforms and scopes), `full` (everything), `script` (a bash script run with the patches applied) |
| `testq/wait.sh ID [--timeout S]` | waits and prints the result |
| `testq/status.sh [--last N]` | daemon state, hold, queued and running jobs, the last results |
| `testq/hold.sh "reason"` / `testq/release.sh` | no new job starts while held; use around merges, commits and builds in the test tree |
| `testq/start.sh` / `testq/stop.sh [--wait\|--now]` | start and stop the daemon |

A scope is `SUITES[:ONLY]`: a comma list of suite names (or `all`) and an optional comma list of test name substrings.
Suite names differ per platform; an unknown name lists the valid ones. If the tree moved, a job fails with
`patch does not apply`: rebase and submit again. The tree must be clean (also its submodule) for a job to start.

## Windows build and Wine helpers

```
cd ../ddb-windows-cross
bin/setup-cross.sh                              # toolchain and libraries (calls scripts/setup_windows_cross.sh)
bin/build-windows.sh debug                      # build into bin/debug of the project
bin/new-prefix.sh automation --project DIR      # a sandboxed Wine prefix and home: the only drive maps to DIR,
                                                # no links to real Documents, Downloads, Desktop or Trash
bin/run-in-wine.sh --prefix automation --dir bin/debug [-- args]   # copy, start under Wine, log, print the pid
bin/wine-stop.sh                                # quit the instance this tool started
```

Rules (never relaxed, also in [AGENT_WORKFLOW.md](AGENT_WORKFLOW.md)): Wine only, no virtual machines; agents use only
the automation prefix; a prefix that maps real user folders or a music drive is refused for automation and used only when
the maintainer asks for a hands-on run; only the instance you started is quit. Details: `docs/WINDOWS_CROSS.md` there.

## Self-tests

`../ddb-windows-cross/tests/smoke.sh` runs the whole queue against a throwaway project in a temp folder (no docker, no
Wine, no real data); `tests/wine-rules.sh` checks the prefix rules with a stand-in `wine`. Run them after changing the tools.
