# Windows cross-build, test machines and the shared test queue: the `ddb-windows-cross` repository

**Windows tests run only on real Windows in a virtual machine, never under Wine** (see
[AGENT_WORKFLOW.md](AGENT_WORKFLOW.md)). The repository still has Wine helpers; agents don't use them for tests.

The tools that are not part of the DeaDBeeF build itself live in a separate repository, a sibling of the main checkout:
`ddb-windows-cross` (no remote yet; a local git repository). Below, `WC` stands for its path (`../ddb-windows-cross` seen
from the main checkout; from a worktree somewhere else use its absolute path). It holds the **test queue** for several
workers (people or agents) that share a test tree, helpers to build the Windows version with the cross toolchain, and the
test machines. It is not specific to DeaDBeeF: everything project-specific is in a
**profile**, and `$WC/config.example.sh` is the DeaDBeeF/ApeKitten profile.

The CI and build scripts used by the Windows build stay in this repository (`ci_scripts/windows_*.sh`,
`scripts/setup_windows_cross.sh`, `scripts/windows_postbuild.sh`; see [ARCHITECTURE.md](ARCHITECTURE.md)); the helpers only
wrap them with the right environment.

Agents: read `$WC/AGENTS.md` first (its quick start is complete). The rules for working with workers, batches and the queue
are in [AGENT_WORKFLOW.md](AGENT_WORKFLOW.md).

## How it finds the configuration: nothing to do per worktree

- One **profile** per project, not per checkout. For DeaDBeeF it is `$WC/profiles/deadbeef.sh` (git-ignored there, a copy
  of `config.example.sh`) with `DDB_WC_REPO` set to any checkout of this repository. The scripts pick it because the
  command runs inside a worktree of this repository (all worktrees share one git repository); a worktree of
  `external/ApeKitten` matches it too. (This repository may later commit the profile as `.ddb-windows-cross.sh` in its
  root; that file would then be used first.)
- The **tree** is the worktree a command runs in. So run the commands from inside a checkout or worktree of DeaDBeeF.
- A **queue** belongs to one test tree: `$WC/testq/start.sh` run inside a checkout makes it a test tree with its own
  queue. From a worker's worktree, `submit.sh` sends the job to the queue whose daemon is running. If two are running,
  choose with `DDB_WC_TREE=/path/to/the/test/tree` in front of the command.
- Data (queues, results, logs, Wine prefixes, run folders) goes to `../ddb-windows-cross-data/<project>/` next to `$WC`,
  outside every checkout. Wine prefixes are shared by all worktrees.

A new worktree (`git worktree add ...`) therefore needs no setup: submit from it as it is. Full rules and troubleshooting:
`$WC/docs/WORKTREES.md`.

## Setup (once per machine)

```
cd "$WC"
cp config.example.sh profiles/deadbeef.sh     # git-ignored; set DDB_WC_REPO to a checkout of this repository
```

Check the platform hooks in the file (`tq_run_win`, `tq_run_gtk3`, `tq_run_gtk4`, `tq_sync`). The cross toolchains are
**not** in the worktrees: the DeaDBeeF profile keeps them once per machine in
`$WC/../ddb-windows-cross-data/deadbeef/toolchain/ddb` (DeaDBeeF's libraries and Meson) and `.../ak` (llvm-mingw, the
pinned Wine, ApeKitten's Wine prefix) and hands them to the build scripts as `WINDOWS_CROSS_DIR`, so a new worktree needs
no toolchain of its own. They are created with `$WC/bin/setup-cross.sh` (it runs both setup scripts of the project).
A fresh worktree needs only its submodules: `git submodule update --init --recursive`. Then, inside the test tree (a
checkout of this repository with `external/ApeKitten`; clean, and nobody edits it by hand while the queue runs):
`"$WC/testq/start.sh"` and `"$WC/testq/status.sh"`. Complete reference: `$WC/docs/TESTQ.md` (concepts, every command,
exit codes, troubleshooting, reuse for another project) and `$WC/docs/CONFIG.md` (all settings and hooks).

An older single `$WC/config.sh` still works as the profile `default`; to move it: stop its daemon,
`mv config.sh profiles/deadbeef.sh`, replace its `DDB_WC_TREE=...` line by `DDB_WC_REPO=/path/to/a/checkout`, start the
queue again inside the test tree (`$WC/docs/WORKTREES.md`).

## The test queue, in short

All workers use the test tree and containers; the daemon runs the jobs **one at a time, oldest first** (also
across two test trees of the project). A worker works in its own git worktrees and never runs make or docker for
tests itself.

The `win` platform of the queue still runs the tests under Wine. Until its hook uses the virtual machine, don't submit `--win`
or `--kind full`: a full run is `--gtk3 all --gtk4 all`, and the main agent runs the Windows suites in the virtual machine.

```
# from inside the worker's worktree: send its commits + uncommitted changes, run the scope, wait for the result
ID=$("$WC/testq/submit.sh" --worker myname --ddb "$PWD" --ak /abs/path/to/ak/worktree \
        --gtk3 SUITES[:ONLY] --gtk4 SUITES[:ONLY] --kind tests --note "what is tested")
"$WC/testq/wait.sh" "$ID" --timeout 1800     # prints result.txt; exit 0 PASS, 1 FAIL, 2 timeout, 3 ERROR
```

| Command (in `$WC/testq/`) | What it does |
|---|---|
| `submit.sh` | queues a job; `--kind tests` (named platforms and scopes), `full` (everything, also Wine: not used, see above), `script` (a bash script run with the patches applied) |
| `wait.sh ID [--timeout S]` | waits and prints the result (finds the job in any queue of the project) |
| `status.sh [--last N]` / `status.sh --all` | the profile, tree, daemon state, hold, queued and running jobs, the last results / every queue |
| `hold.sh "reason"` / `release.sh` | run inside the test tree: no new job starts while held; use around merges, commits and builds in the test tree |
| `start.sh` / `stop.sh [--wait\|--now]` | run inside the test tree: start and stop its daemon |

A scope is `SUITES[:ONLY]`: a comma list of suite names (or `all`) and an optional comma list of test name substrings.
Suite names differ per platform; an unknown name lists the valid ones. If the tree moved, a job fails with
`patch does not apply`: rebase and submit again. The tree must be clean (also its submodule) for a job to start.

## Windows build

Run from inside a checkout or worktree of DeaDBeeF:

```
"$WC/bin/setup-cross.sh"                          # toolchain and libraries (calls scripts/setup_windows_cross.sh)
"$WC/bin/build-windows.sh" debug                  # build into bin/debug of the current worktree
```

Run and test the result in the Windows test machine (below), never with the Wine helpers of `$WC/bin`. Details of the build:
`$WC/docs/WINDOWS_CROSS.md`.

## Test machines

The Windows machine is for all Windows tests, at any time: the test suites, trial runs and UI checks. The Linux one, and the
UI test plan, are for the stabilization phase at the end of a cycle. In the MirrorHall container `uilab` can't start machines:
use `mirror vm` there (`mirror vm baselines`, `mirror vm help`).

`$WC/uilab` runs real desktops without a window: Windows 11 (`win11`) and Ubuntu with GNOME (`ubuntu`) in QEMU, macOS (`mac`)
in Tart, with screenshots, mouse and keyboard for an agent. Run from inside a checkout of DeaDBeeF:

```
"$WC/uilab/vm.sh" start win11 && "$WC/uilab/vm.sh" wait win11      # throwaway; then put, desktop, spawn, get
"$WC/uilab/ui.sh" win11 click 800 366 , key f2 , shot /abs/path/shot.png
"$WC/uilab/vm.sh" stop win11                                       # every change in the machine is gone
```

Rules (also in [AGENT_WORKFLOW.md](AGENT_WORKFLOW.md)): main agents only; only these machines, never the maintainer's own in
UTM; only generated files; real deletes only here, in a throwaway run, on files generated for the check; don't stop a machine
that another agent started. Commands, setup and known traps: `$WC/docs/UILAB.md`.

## Self-tests

`$WC/tests/smoke.sh` runs the whole queue against throwaway projects and worktrees in a temp folder (no docker, no Wine,
no real data); `$WC/tests/wine-rules.sh` checks the prefix rules with a stand-in `wine`. Run them after changing the tools.
