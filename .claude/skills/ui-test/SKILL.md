---
name: ui-test
description: Check DeaDBeeF by mouse and keyboard on a real Windows, Linux (GNOME) or macOS desktop in the throwaway test machines of ../ddb-windows-cross/uilab, and record the results in docs/plans/ready-to-test.md. Use in the stabilization phase at the end of a cycle (when all approved items are finished), when the user asks for UI tests, for the open points of the checklist, or to see how something looks or behaves on a real system. During development use Wine and the containers instead.
---

# UI tests in the test machines

Arguments: the machine, `win11`, `ubuntu` or `mac`, and optionally the points to check. Without points: all open ones of that
system in `docs/plans/ready-to-test.md`.

## Before you start

- Read `../ddb-windows-cross/docs/UILAB.md` (commands, traps) and the safety rules in `docs/AGENT_WORKFLOW.md`. Both are
  binding. In short: main agent only, throwaway runs only (`start`, never `prepare`), only generated files, never the
  maintainer's virtual machines in UTM, real deletes only on files made for that check.
- `win11` and `ubuntu` are for the end of a cycle, after the merge and the full test suite. If that isn't where the work is,
  say so and use Wine or the containers, unless the user asked for the machine.
- `vm.sh status`: if a QEMU machine runs and you didn't start it, another agent uses it. Ask that agent, don't stop it. Only
  one QEMU machine runs at a time; `mac` may run next to it.

`WC` below is `../ddb-windows-cross`. Run everything from inside a checkout of DeaDBeeF.

## Steps

1. **Choose the points.** Read the open ones, and for each the steps and the expected result. Leave out what the machine can't
   show (sound, smoothness, real graphics cards, several monitors, media keys) and matters of taste: those get "needs you",
   with screenshots. Never test GTK4, Narrator or `GDK_BACKEND=x11`.
2. **Get the build.** Use the skill `jetrunner`: look for a finished build of the exact commit first, and start one only if
   there is none. Note the commit and the build number. Windows: the x86_64 zip. Linux: the aarch64 archive. Mac: the
   universal zip.
3. **Make the test files.** Silent tracks, generated in the data folder or a scratch folder (Python's `wave`, then `afconvert`
   or `flac`), about 20 seconds each, named so that a screenshot shows which is which (`track 01` to `track 10`).
4. **Start**: `$WC/uilab/vm.sh start NAME`, `wait NAME`, then about 9 more seconds for the Windows desktop. Copy the build and
   the files in with `put`, unpack, start the player:
   - Windows: `desktop win11 tar -xf …`, then `spawn win11 'C:\…\deadbeef.exe' 'C:\…\tracks'`, all below `C:\ddbtest`.
   - Linux: `exec ubuntu tar …`, then `spawn ubuntu …`.
   - Mac: `exec mac ditto -x -k FILE.zip FOLDER`, then `exec mac open -a FOLDER/DeaDBeeF.app FILES`. Pass the files, not only
     a folder.
5. **Check each point.** Take a screenshot first and read the coordinates from it; don't guess them. Put the actions of one step
   into one `ui.sh` call, separated by `,`, with a `shot` after each state that matters. Several pictures cut to the window
   and joined into one are quicker to look at.
6. **Look at every screenshot** before you decide. "The command succeeded" is no result. If something is wrong, first make
   sure that the steps were right: did the click hit, did the key arrive, did another window open on top? Then repeat it once
   from a clean state. No longer series: stress tests need the maintainer's permission.
7. **For a fix**, run the same steps on a build without it, if there is one. They must fail there; if they don't, the check
   proves nothing, and that belongs in the report.
8. **Stop the machine** when you're done, also after a failure: `$WC/uilab/vm.sh stop NAME`.

## Recording the results

Read `ready-to-test.md` again right before the edit; other agents write to it as well.

- Add a line below the point, and leave the maintainer's text and ticks as they are:
  `  - Claude, 2026-12-26, mac (macOS 27.3), 96848c3ed (JetRunner 233): passed. What was done and seen, in a few words.`
- The result is `passed`, `failed` or `needs you`. Name every part that wasn't tried.
- The box `[ ]` is the maintainer's. Tick it only when the maintainer has said that your result is enough for that list, and
  then say at the head of the list that it was you.
- Screenshots which show a fault go to `docs/plans/screenshots/`, named after the item. The rest stays in the data folder.
- **A failure isn't fixed at once.** Check `task_history.md` and the backlogs for it first, then add it to "New" with the
  steps, the machine, the build and the probable cause, marked as such.

## Report

Per system: what passed, what failed, what needs the maintainer, what wasn't tried, with the machine and the build. Show a
screenshot for each fault. Never present a result as the maintainer's own test.
