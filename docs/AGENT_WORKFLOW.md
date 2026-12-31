# Working rules for agents (backlog work, workers, tests, merging)

These are the standing rules for AI agents (and humans) for any work in this repository, on all platforms. They come from the
maintainer's instructions; where the maintainer gives a new instruction in a session it wins over this file, and this file
should then be updated. Rules for the code itself are in
[CODING_GUIDELINES.md](CODING_GUIDELINES.md), the layout of the repository is in [ARCHITECTURE.md](ARCHITECTURE.md), and what
counts as third-party code is in [3RD_PARTY_CODE.md](3RD_PARTY_CODE.md).

## Roles

- **Main agent (conductor)**: talks to the maintainer, keeps the backlog and the plan files, plans the batches, merges and
  pushes the results of the workers, runs the shared test queue, and builds the macOS (Xcode) check for cocoaui changes.
- **Workers (subagents)**: each implements one backlog item (or a few closely related ones) in its own temporary git
  worktrees and hands back a report. Workers use the most capable model the maintainer has named for subagents (currently
  Opus). Workers never push, never merge, and never touch the shared test tree.
- **The maintainer decides.** Anything that needs a product or behaviour decision, a risky redesign, a change that is visible
  on macOS, or a history rewrite is put to the maintainer; it is not guessed. In autonomous mode (the maintainer says so
  explicitly) small decisions are made and documented, and the rest is reported.

## Backlog

- The backlog files hold only the items which are not completed: new, approved, running and on hold. They are kept
  outside of this repository, in `../deadbeef-attachments/plans/`. Beside it are `screenshots/`, `designs/` (design documents of
  finished work), `artwork/`, `reference/` and `tools/`. Working files of all kinds go there, never into this repository.
- **A completed item is moved from its backlog file to `task_history.md` in the same folder**, right after its completion, with its
  completion status: for example `done`, `no-bug`, `dropped`, `wontfix`, `by-design`, `known-gtk4`, `duplicate`. "Completed"
  means that no more work is planned, whatever the reason. The history keeps the id, what it was about, the cause or the
  reason for the decision, and the evidence (commits, test jobs, what was not verified).
- **Before opening a new item, always check the history** for the same fault or question. What is recorded there as known, by
  design or won't fix is not opened again, unless there is something new; then the new item names the old one. A fault which
  was `done` and comes back is a regression: open a new item which names the old one.
- New findings and bug reports are added to the backlog (a "New"/untriaged section or a new item number); they are not
  worked on at once, unless the maintainer says so. A message that arrives while a task runs is added to the backlog, not
  acted on immediately, unless it is an answer to a question or a correction of the running task.
- Items are triaged by the maintainer: one question per item with the choices approve / on hold / drop / refine. Approved
  items are worked on; items on hold and untriaged items are not started. Items the maintainer drops or closes move to the history.
- After each finished item the main agent posts the whole backlog table (`#`, item, status: done, running, queued) and the
  lists of items that are on hold, dropped, untriaged or waiting for the maintainer. If `mirror status help` works, it reports
  them with `mirror status set` or `mirror status update` and writes the line `[mirror status]` where the table belongs;
  otherwise it writes the table by hand. This applies wherever these rules say to post the table.
- Reordering and grouping of the backlog is allowed on request (for example: ApeKitten items together, build system and
  install items together).

## Cycles and batches

- A **cycle** is the work on the whole list of approved items, from the maintainer's go to the final tests. Items which are
  approved while it runs belong to it. A **batch** is one group of up to 5 parallel workers, on disjoint areas where
  possible. A cycle has as many batches as its list needs.
- **After each batch**: pause, merge everything, run **one full test suite** on the merged tree (all GTK3 and GTK4 suites
  through the test queue, `--gtk3 all --gtk4 all`, and all Windows suites in the Windows virtual machine), and post the table.
  If a regression or a problem shows up, **bisect and fix it as one task**. Then start the next batch if approved items are
  left. The UI test plan for the test machines isn't run between batches.
- **At the end of a cycle**, when every approved item is finished and merged and the full suite of the last batch has
  passed, **update the translations first**: add the texts which are new or changed since the last cycle to the `po` files of
  the **fully translated languages**, and translate them there. A language counts as fully translated when nothing in its
  file was untranslated or fuzzy before the new texts were added (`msgfmt --statistics`). The other languages are left as they
  are. This is part of the cycle and comes before the test machines are used, so that the builds tested there have the final
  texts.
- Then comes the **stabilization phase**: make release builds of that commit, write a test plan for the test machines,
  carry it out there, and report. The plan is a working file of the agent, not a checklist for the maintainer. The results go
  to the items in `task_history.md`, with what wasn't tried.
- **Merging to `master` and cherry-picking to a release branch happen only when the cycle is fully done**: the translations,
  the release builds and the tests in the test machines are finished, and the results are reported. Until then the work stays
  on the feature branch, also a fix which is meant for the next release candidate. Don't offer either of them earlier. Both
  still need the maintainer's word.
- **Clean up the scratchpad at the end of every cycle**: delete every scratchpad file used during the cycle, unless it needs
  saving. Files which need saving are kept and reported to the maintainer, with their full paths and the reason, and the
  report is repeated until the maintainer reacts.
- Workers run **only fast, scoped tests** for their item. No worker runs the full test suite. Scoped means tests chosen by
  name (`SUITE:part_of_a_test_name`) which show the fault or cover a function that was changed, about 30 seconds of tests per
  job. A whole suite does not count as scoped. The exception is a change of code which many views share (painting, layout,
  event dispatch): then the suites of that code may run once, on the final commit, and the job's note and the report say why.
- **No stress tests without permission.** They are off by default, for workers and the main agent: no repeated runs of the
  same test or application run to raise the odds of a failure, no long loops of actions, no load or endurance runs. One run
  without the fix and one with it are enough evidence. If a problem seems to need a stress test, say why and how long it
  would take, and run it only after the maintainer has agreed; a permission is for that one case.
- **Windows tests run only on real Windows, in a virtual machine, never under Wine.** This covers the test suites, trial runs
  of the application and UI checks, during development too (see "Safety rules"). Collect the Windows checks of several items
  into one run of the machine where possible, with scoped tests and short runs of the application.
- **Cheap tests during development, expensive ones at the end.** For Linux, use the containers freely while items are being
  worked on; the real Linux desktop in the test machines is used only in the stabilization phase at the end of a cycle, for
  what the containers can't show. The UI test plan for Windows also belongs to that phase. A fault found there is fixed with
  scoped tests again, and checked once more in the test machine.
- A regression caused by an already merged change is fixed as one task by one worker (reproduce, bisect by measurement, fix
  with a test that fails without the fix); the culprit is reported to the maintainer as soon as it is known.
- A new cycle starts only at the maintainer's word. Do not start new items after the current batch when the maintainer has
  said to stop; wait for the go.

## Workers

- Each worker gets a written brief (the item text, the evidence, the base commits, the worktree paths, the rules here, what
  to report). The brief must be correct: check facts (for example which graphics API the Windows backend uses) before
  writing them down.
- Worktrees: `<ApeKitten checkout>/external/ApeKitten` and the DeaDBeeF checkout each get a worktree per item on a branch
  `wt/<item>`, based on the current tips of the feature branches. A worker edits and commits only there.
- Files are changed with the editor tools of the agent, not with sed/python/heredoc scripts. No `git stash`, `git clean` or
  `git checkout --` in a shared tree.
- A worker commits clean fix commits (and the tests), without temporary benchmark or debug code; temporary
  instrumentation is kept out of the final branch. Commit messages are in the project's style and describe the change in
  words.
- Backlog item numbers (`N123` and the like) are never written into tracked files (code, comments, tests, docs, ChangeLog)
  or into commit messages, in either repository. They exist only in the plan file and in reports to the maintainer.
- The hand-back report states: what was done per item with the evidence (test names, queue job results), the commits, the
  changed files, the cocoaui files for the macOS build, what is not verified (macOS, real Windows), and new findings.
  Findings that are not part of the item go into the report, not into the code.

## The shared test queue

- There is one shared test tree (the feature-branch checkout and its ApeKitten submodule) and two Linux containers (GTK3/GTK4
  build and tests for ApeKitten, the DeaDBeeF CI build). Everything that builds or runs tests goes through
  the **test queue**, which runs jobs strictly one at a time, oldest first. Workers submit jobs and read result files; they
  do not run make or docker themselves. The queue and its documentation are in the sibling
  repository `../ddb-windows-cross`; how to set it up and use it: [WINDOWS_CROSS_TOOLS.md](WINDOWS_CROSS_TOOLS.md).
- **Windows tests are the exception**: they run in the Windows virtual machine, by the main agent. The queue's Windows
  platform still runs the tests under Wine, so don't submit `--win` or `--kind full` until its hook uses the virtual machine.
  A worker names the Windows tests of its item (`SUITES:ONLY`) in its report; the main agent runs them before the merge.
- A job sends the worker's commits (a patch against the tree's HEAD) and runs the chosen suites per platform. If the tree
  moved (`patch does not apply`), rebase the worker branch and submit again.
- Suite names differ per platform (Windows names differ from the GTK names); the unknown-suite error lists the valid ones.
- Script jobs (real-app benchmarks, screenshots) are kept short (a few minutes) with per-step timeouts. A hung or runaway job
  is killed by the main agent.
- The main agent can **hold** the queue (no new job starts) to merge or to build; hold, then merge, then release.
- Test results to look at: passed/failed counts, the failing test names, the compiler warnings (must be 0).
  A test that fails identically on the unchanged base is not caused by the change; say so with the job id.

## Merging (main agent)

1. The worker's branch is rebased onto the current tips; the scoped job is repeated if the rebase touched anything.
2. For cocoaui (macOS UI) changes: build the changed files with a real `xcodebuild` on the Mac; warnings are errors.
3. Hold the queue. Fast-forward the ApeKitten submodule (`git merge --ff-only`), push it, then merge the DeaDBeeF branch and
   commit the submodule pointer ("build: update the ApeKitten submodule"), push. Remove the worktrees and the `wt/<item>`
   branches. Release the queue.
4. Commit and push are done per item on the **feature branch** only. `master` / `main` and the release branches
   are changed and pushed only when the cycle is fully done and the maintainer asks. A force-push or any history edit needs
   the maintainer's explicit approval (and then uses a lease and keeps a local backup branch of the old tip).
5. Commit messages end with the co-author line given by the tooling; they never contain a session-link line.
   Do not commit before the maintainer has tested and asked for it, except for the per-item merges of the backlog work above.

## Safety rules (never relaxed)

- **No Wine for tests**: agents never run the test suites or the application under Wine, on the Mac or anywhere else, also not
  as a quick check or when no virtual machine is available. Without one, report the Windows part as not verified. A result
  from Wine doesn't count as a Windows test.
- **Test machines**: all Windows tests, and what needs a real GNOME or macOS desktop, run in the test machines of
  `../ddb-windows-cross/uilab` (see [WINDOWS_CROSS_TOOLS.md](WINDOWS_CROSS_TOOLS.md)), or in the MirrorHall container in those
  of `mirror vm`, and in no other virtual machine. Only a main agent uses them, not a worker. The Windows one may be used at
  any time for Windows tests, the Linux one only in the stabilization phase of a cycle (see
  "Cycles and batches"). Runs are throwaway (`vm.sh start`); `prepare`, which keeps the
  changes, is only for setting a machine up. No shared folders, and only generated files go in. Never stop a machine that
  another agent started. The maintainer's own virtual machines in UTM are never started, changed or used.
- **Deleting / trashing files**: no automatic test ever executes the real delete or recycle-bin path. Such code is tested
  with mocks only (assert that the correct API is called). Cleaning up a test's own temporary files is fine. The one
  exception: in a throwaway run of a test machine a UI check may really delete or trash files, and only files generated for
  that check. It never applies in the containers, on the Mac itself, or in a `prepare` run.
- **Private data**: the maintainer's media library database and any real music are private. They are used only inside the
  container or a scratch folder, are never committed, never pasted whole into logs or screenshots, and the copies are deleted
  after each job. **No audio test files are added to the repository**, nothing like that is ever pushed; generate silent
  tagged files in the scratch space instead.
- **Mac samples** (`examples/`) are immutable: they change only with the maintainer's approval.
- The user's personal details (name, e-mail) are not put into requests to outside services.
- Stop only the processes you started, by their id. Never touch the maintainer's running application or prefix unless asked.
- Docker clean-up (pruning, restarting the containers) happens only when necessary and when no worker is using them.

## Design rules for the port

- **ApeKitten** is a separate library (submodule `external/ApeKitten`): own Objective-C runtime, Foundation and AppKit for
  Linux (GTK3, GTK4) and Windows (Win32 with GDI+, no Direct2D); behaviour is compared against Apple's AppKit; AppKit
  signatures are implemented, a stub is allowed only with an `APEKITTEN STUB` marker and an entry in its `docs/STUBS.md`.
  ApeKitten does not depend on a C++ runtime library; its tracked text stays project-agnostic and new files carry the MIT header.
- The Command/Control (and similar) key mapping lives in the application, not in ApeKitten; ApeKitten reports physical
  modifiers.
- **UI layout changes: macOS first.** Implement every layout change in `plugins/cocoaui` on macOS and check it there in the
  running application (a build alone is not enough). Then test the same layout on Linux and Windows. Only if something is
  misaligned there while macOS is right, fix ApeKitten; do not bend the application's layout to suit a port.
- Changes to `plugins/cocoaui` must keep macOS behaviour identical unless the item says otherwise, and must build with
  warnings as errors on macOS. Keep all build systems in sync when files are added (Makefiles, Meson lists, the Xcode project).
- Fix what the item says; do not redesign. A fix needs a test that fails without it (or, for the real-app UI, before/after
  screenshots and the numbers).

## Reporting to the maintainer

- Say plainly what was done, what was verified and how, and what was not verified (real Windows, macOS). Do not claim a fix
  works without evidence. UI fixes are reported with a screenshot.
- Agents do the testing, in the test machines too. The maintainer uses the player every day and reports what they notice; don't
  keep lists of things for them to test. What no machine can show is named in the report, once.
- A check done by an agent in a test machine is reported as such (which machine, which build, the date, a screenshot) and is
  never presented as the maintainer's own test. How it sounds, how smooth it is and matters of taste stay with the maintainer.
- Performance claims come with before/after numbers measured the same way.
