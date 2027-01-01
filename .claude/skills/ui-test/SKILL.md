---
name: ui-test
description: Check DeaDBeeF by mouse and keyboard on a real Windows, Linux (GNOME) or macOS desktop in the throwaway test machines of ../ddb-windows-cross/uilab (in an IronLegion container with "iron vm"), and record the results in ../deadbeef-attachments/plans/task_history.md. Use in the stabilization phase at the end of a cycle (when all approved items are finished), when the user asks for UI tests, or to see how something looks or behaves on a real system. Windows is tested only on a real Windows machine, never under Wine; for Linux use the containers during development.
---

# UI tests in the test machines

Arguments: the machine, `win11`, `ubuntu` or `mac`, and optionally the points to check. Without points: what the items of the
current cycle changed on that system. Write these points into a test plan in the scratch folder first.

## Before you start

- Read `../ddb-windows-cross/docs/UILAB.md` (commands, traps) and the safety rules in `docs/AGENT_WORKFLOW.md`. Both are
  binding. In short: main agent only, throwaway runs only (`start`, never `prepare`), only generated files, never the
  maintainer's virtual machines in UTM, real deletes only on files made for that check.
- `win11` may be used at any time, because Windows tests never run under Wine; keep runs during development short and scoped.
  `ubuntu` is for the end of a cycle, after the merge and the full test suite. If that isn't where the work is, say so and use
  the containers, unless the user asked for the machine.
- Directly on the Mac, use `uilab` and Slingshot (skill `slingshot`) as described in the steps. In an IronLegion container (the
  command `iron` exists) they aren't available: do the same steps with the commands of "In an IronLegion container" below.
- `vm.sh status`: if a QEMU machine runs and you didn't start it, another agent uses it. Ask that agent, don't stop it. Only
  one QEMU machine runs at a time; `mac` may run next to it.

`WC` below is `../ddb-windows-cross`. Run everything from inside a checkout of DeaDBeeF.

## Steps

1. **Choose the points.** Write down for each the steps and the expected result. Leave out what the machine can't
   show (sound, smoothness, real graphics cards, several monitors, media keys) and matters of taste: those get "needs you",
   with screenshots. Never test GTK4, Narrator or `GDK_BACKEND=x11`.
2. **Get the build.** Outside of a container, or whenever it's available, use Slingshot directly, with the skill `slingshot`. Only in
   an IronLegion container without it use `iron jet` (see below). Either way: look for a finished build of the exact commit first, and start one only if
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

## In an IronLegion container

The steps and rules are the same, only the commands differ. `iron vm help COMMAND` and `iron jet help COMMAND` have the details.

| On the Mac | In the container |
|---|---|
| skill `slingshot`, `slingctl` | `iron jet projects`, then `iron jet builds PROJECT --commit HASH`, `iron jet artifacts ID`, `iron jet get ID ARTIFACT NEW_FOLDER` |
| `win11`, `ubuntu`, `mac` | the names in `iron vm baselines`, with notes about each. If the one you need is missing, ask the maintainer to allow it |
| `vm.sh status` | `iron vm list` (only your own machines) |
| `vm.sh start NAME`, `wait NAME` | `vm=$(iron vm start BASELINE)`, then `iron vm wait $vm --desktop`. Never `--keep` |
| `vm.sh put`, `get` | `iron vm put $vm FILE PATH`, `iron vm get $vm PATH FILE`. The folder of PATH has to exist: make it first |
| `vm.sh desktop`, `exec` on Linux and the Mac | `iron vm run $vm --desktop -- PROGRAM ARGUMENTS` |
| `vm.sh exec` on Windows | `iron vm run $vm -- PROGRAM ARGUMENTS` |
| `vm.sh spawn` | `iron vm run $vm --desktop --timeout 3600 -- PROGRAM ARGUMENTS`, kept running in the background: the player ends with it |
| `ui.sh NAME click … , shot FILE` | `iron vm input $vm click … , key …`, then `iron vm shot $vm FILE`. `input` has no `shot` and no `sleep`: one call for each state that matters |
| `vm.sh stop NAME` | `iron vm stop $vm` |

- **A build that doesn't exist yet** is requested with `iron jet run`. It starts after the maintainer has approved it in
  IronLegion, or at once if the maintainer allows that for the project. A denial is final. The commit has to be on a branch that Slingshot knows, so it may have to be pushed first.
- One machine with Linux or Windows and one with macOS run at a time on the whole Mac. `start` waits for its turn,
  possibly for hours: run it in the background and go on with other work. `iron vm queue` shows your waiting starts.
- The machines have no network. Copy everything in, and copy the results out before the stop.
- Shell variables may be gone in the next command: `iron vm list` shows the name again.
- Real deletes: ask the maintainer before the first one in such a machine, also with generated files.
- If `../deadbeef-attachments` isn't mapped, put the results into the report, in the form of "Recording the results", and save the
  screenshots in a mapped folder outside of the repository.

## False alarms, and how to avoid them

Each of these looked like a fault of the player and was a mistake of the test.

Setup:
- **Settings not read.** On Windows they are in `%APPDATA%\deadbeef\config`, but in `deadbeef-x86_64\config\config` if the
  package has a `config` folder (all zip packages before 1.11.0-RC1 have one). On the Mac they are in
  `~/Library/Preferences/deadbeef/config`, on Linux in `$XDG_CONFIG_HOME/deadbeef/config`. Prove that yours were read before
  the first check: one hotkey and one other setting from the file must work. If *nothing* works, suspect the setup, not the player.
- **Quit the player before you change its settings**, it writes them when it quits.
- **Keep your hotkeys off the default ones.** F9 shows the sidebar on Windows and F11 the full screen; a second action on F9 never
  ran. Settings > Hotkeys marks conflicts with a triangle.
- **Write media library folders with `/` on Windows.** With `\` a warning is logged, and the Log opens in front of the player.
- **Dark mode on Linux doesn't reach a player with its own `XDG_CONFIG_HOME`**: GNOME's settings database is below that folder too, so
  the player sees the default theme. Link it in: `ln -s ~/.config/dconf $XDG_CONFIG_HOME/dconf`.
- **Changing a system setting while the player runs** may have no effect (keyboard navigation with `defaults write` on the Mac):
  restart the player before you judge.
- **After another screen scale the windows are at other places**: take a new picture before the next click.
- **Playback goes on during the check**: the cursor follows the track, and the list looks as if a key had moved the selection.
  Stop the playback first, unless the check is about it.
- **The null output runs at full speed** unless the settings have `nullout.realtime 1`: the player then uses more than two cores while
  a track plays, and windows and typed text come seconds late. Always set it together with `output_plugin nullout`.
- **A killed player isn't a clean start**: the next one reports "We had a crash" and opens the Log in front of the player. Quit it
  from its menu, or close the Log first.

Keys and clicks:
- **The first key after a start can be lost**, because the window isn't active yet (its title is grey). Click into the list first.
- **The Log can open by itself and take the keys** ("Auto-open this window on errors"). Look for it at the start and close it with
  its close button; Escape doesn't close it.
- **Escape doesn't close everything.** Settings and the Log stay open, and so does a question without a "Cancel" button ("Removing
  Playlist": use Enter for "No"). The next keys then go to that window: F11 puts Settings into full screen, and three pictures of
  "three" questions show the same one. Take a picture after closing.
- **No hotkey works while all windows are hidden**, because there are no global hotkeys. Keep another window of the player in front,
  such as the equalizer. To get the player back, start it again.
- **A click into the empty part of the list clears the selection**, and then the commands for tracks rightly do nothing.
- **Menus change their length** (macOS adds items for tabs after a while), so an item isn't always at the same place: open the
  menu, take a picture, then click.
- **Undo undoes the last thing that really happened.** After a "Crop" which didn't run, Ctrl+Z took back the adding of the files,
  and the list was empty.
- **A click beside the target goes to the window or desktop behind it**, and the next keys go there too. The coordinates of a joined
  or scaled picture aren't those of the screen: take them from a single, full `shot`.

Reading the pictures:
- **Don't judge small things in a scaled-down picture.** A status bar was "there" in a joined picture and missing in the original.
  Cut out the part in question and look at it at full size, for "it works" as well as for "it fails".
- **Know the state before the first press.** A command which toggles needs a picture before and after. Joined pictures of different
  window heights are easily mixed up.
- **Two identical pictures can mean a slow player, not a dead one.** Take another after 5 seconds, and look at the time played and
  the CPU load before you write "hangs".

Before you call it a fault: read the full picture, repeat the exact steps once, then change one thing at a time (another window in
front, playing or stopped, before and after the first menu). Run the same steps on the build before the change: only that tells
whether the change caused it. If you were wrong, say so, and add the trap to this list.

## Recording the results

There is no checklist for the maintainer: your result counts, and the maintainer reports what they notice in daily use.

- Add the result to the item in `../deadbeef-attachments/plans/task_history.md`. Read the entry again right before the edit;
  other agents write to the file as well:
  `Claude, 2026-12-26, mac (macOS 27.3), 96848c3ed (Slingshot 233): passed. What was done and seen, in a few words.`
- The result is `passed`, `failed` or `needs you`. Name every part that wasn't tried.
- Screenshots which show a fault go to `../deadbeef-attachments/screenshots/`, named after the item. The rest stays in the data folder.
- **A failure isn't fixed at once.** Check `task_history.md` and the backlogs for it first, then add it to "New" with the
  steps, the machine, the build and the probable cause, marked as such.

## Report

Per system: what passed, what failed, what needs the maintainer, what wasn't tried, with the machine and the build. Show a
screenshot for each fault. Never present a result as the maintainer's own test.
