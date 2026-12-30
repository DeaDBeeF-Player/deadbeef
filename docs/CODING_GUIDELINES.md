# Coding guidelines

## Coding style (1st-party code)

`.clang-format` at the root describes the style. Match the surrounding code, and don't reformat lines you aren't changing.

C / C++ / Obj-C common:
- 4-space indentation, no tabs, 120-column limit.
- K&R braces on the same line (functions too), `else` on a **new line** after `}`:
  ```c
  if (x) {
      ...
  }
  else {
      ...
  }
  ```
- Always use braces, even for one-line bodies. No single-line `if`/loops/functions.
- A space before the opening paren in C function calls and declarations: `foo (a, b)`, `sizeof (x)`, `if (`, `for (`.
  (Older/newer code is sometimes inconsistent; follow the file you're in.)
  Exception: the localization macros are always written without the space: `_("text")`, never `_ ("text")`, even though
  older code in the file may use the latter.
- Return type on its own line for top-level C function definitions and prototypes:
  ```c
  static int
  pnull_play (void) {
  ```
- Pointer star binds to the name: `char *s`.
- Preprocessor indent after hash: `#    define`.
- Names are `snake_case` for C functions, variables, and types; public API types use `ddb_`/`DB_` prefixes
  (`ddb_playItem_t`, `DB_functions_t`). Static helpers inside a plugin take the plugin prefix.
- Prefer `static` for file-local symbols. Plugins access the core via a global `static DB_functions_t *deadbeef;`
  (cocoaui: `extern DB_functions_t *deadbeef;`) and expose a `<name>_load (DB_functions_t *api)` entry point.
- Debug tracing: the `//#define trace(...) { fprintf(stderr, __VA_ARGS__); }` / `#define trace(fmt,...)` pattern,
  or `deadbeef->log_detailed` / `deadbeef->log`.
- Memory/refcounting: playlist items and playlists are refcounted (`pl_item_ref`/`pl_item_unref`,
  `plt_ref`/`plt_unref`). Every get/alloc must be balanced. Use `pl_lock`/`pl_unlock` around playlist traversal.
  Metadata strings come from the metacache (`metacache_add_string`/`metacache_remove_string`) where applicable.
- C code should stay portable (Linux/macOS/Windows via mingw). Keep `#ifdef __APPLE__`, `#ifdef __linux__` and
  `#ifdef _WIN32` to a minimum, in Objective-C too: when the platforms need different code, declare one interface in a
  shared header, and implement it in a separate source file for each platform. The build systems choose the file, and
  the code which calls it has no conditionals. An `#ifdef` is fine where a separate file makes no sense, for example
  around an `#include` or a single constant.
- Every new 1st-party source file (C, C++, Obj-C, headers, ...) must contain the license header block from
  `shortlicense.zlib` in the repo root, copied verbatim, and it is the only file header: remove the default Xcode-template header
  (`//  File.m`, `//  Created by ...`) from new files. Plugins may be GPL/LGPL; check the plugin's `COPYING` and match the neighbors.

Objective-C (cocoaui):
- Existing files have the Xcode-template file header (`//  File.m`, `//  DeaDBeeF`, `//  Created by ...`, `//  Copyright © YEAR Oleksiy Yakovenko. All rights reserved.`); new files use the zlib license header instead (see above).
- `#import` for Obj-C headers, ARC, `@property (nonatomic)` with class extensions for private state.
- Method braces are usually on the same line: `- (void)foo {`. Early-return guard style (`if (!self) { return nil; }`).
- UI is built from XIBs in `plugins/cocoaui/XIB` or next to their controllers; controllers are `*ViewController` /
  `*WindowController`.
- Cocoa-specific C helpers that need to be shared use `.c` files (e.g. `keyboard_shortcuts.c`), so they stay unit-testable.
- Prefer instance methods with a `sharedInstance` class property over static/class methods on helper/manager classes
  (e.g. `LayoutManager`), so instances can be created and isolated in unit tests.
- User-visible strings are wrapped in `_(@"...")` of `Utility/Localization.h`, with `P_()` for numbers and nouns; not
  `NSLocalizedString`. The English texts are the same as in the GTK UI, so that both use one translation. Code never
  compares or stores a translated text. Cancel buttons of alerts get `keyEquivalent = @"\033"`, since AppKit only gives
  Escape to the English title.

GTK UI:
- User-visible strings are wrapped in `_("...")` of `shared/localization.h`. Don't use gettext or GLib's translation
  functions: they don't see DeaDBeeF's translations.
- All code dependent on GTK must be buildable with GTK 2.16 and GLib 2.19.7 (matching `static-deps/lib-x86-64/gtk-2.16.0`; GTK3 static deps use GTK 3.10.8 / GLib 2.40.0). Newer GTK or GLib API usage is allowed, but must be guarded with version conditionals (`GTK_CHECK_VERSION` / `GLIB_CHECK_VERSION`) and implemented via compatibility shims in `support.c`/`support.h` in the relevant modules.

Windows:
- The player must work on Windows and on Wine. Avoid Windows features which are unavailable on Wine. This applies to
  ApeKitten's Windows backend too. It is a rule for the choice of features, not for testing: agents run Windows tests only
  on real Windows (see [AGENT_WORKFLOW.md](AGENT_WORKFLOW.md)).

## Adding and removing source files

When adding or removing source files, update **every** relevant build system: Meson (Linux, Windows), and the Xcode
project (macOS; use the Xcode tools to add files to targets).
Every file added to the Xcode project must be inserted at its alphabetically sorted position within its group (and
within the target's build phases), not appended at the end.

Meson:
- The `meson.build` files glob the sources (`glob_cmd`, see `meson/list_files.py`), so a new file is usually not listed
  anywhere. Check the `meson.build` of its folder: the glob may not reach it, or it may need to be excluded. The syntax
  is `--exclude=PATTERN` (ending with `/` for a folder) and `--add=FILE` for a single file, always with `=`.
- Meson does not notice added or removed files: run `meson setup --reconfigure <builddir>`.
- A new plugin needs `plugins/<name>/meson.build`, its file name in `plugin_names` (`meson/plugins`), an option in
  `meson_options.txt`, and an entry in `meson/features` (including `summary_order`).

## Tests and building

- macOS: use the Xcode `BuildProject` tool on `osx/deadbeef.xcodeproj`. The main scheme is `deadbeef`, and its test
  action runs the unit tests (`Tests` scheme). Other schemes: `Integration Tests`, `ddbcore`, `googletest`,
  `DeaDBeeF GTK2/GTK3`. CI equivalent:
  `xcodebuild test -project osx/deadbeef.xcodeproj -scheme deadbeef -configuration Release`.
- macOS: tests which open windows belong to the target `IntegrationTests`. They run in the player itself and are not part
  of the CI. Run them only with the scheme `Integration Tests`: it sets a home folder of its own
  (`/tmp/deadbeef-integration-tests`), without which the player would start with the user's settings and playlists.
- Known issue, macOS: the application of the `DeaDBeeF GTK3` scheme doesn't work outside of Xcode, so run it from Xcode.
  Started in another way (Finder, `open`), it keeps running without a window, because the GTK plugin is not loaded. The
  probable cause: the plugin needs `libjansson.dylib`, which the target doesn't copy into the application. The
  `DeaDBeeF GTK2` target doesn't copy it either.
- Builds are fast (incremental builds often take only a few seconds), because the project is almost entirely C and
  Objective-C, with no Swift and very little C++. A build that finishes in 1-2 seconds is normal, not a sign that it
  was skipped or is broken.
- Linux: `CC=clang CXX=clang++ OBJC=clang meson setup build` (once), then `meson compile -C build`. A single target:
  `meson compile -C build <target>`, e.g. `mp3` or `ddb_gui_GTK3`. See [BUILDING_LINUX.md](BUILDING_LINUX.md) for the options.
- Linux unit tests: `meson test -C build --print-errorlogs` (GoogleTest; a part of the suites:
  `GTEST_FILTER='PlaylistTests.*'`). A plain `meson compile` doesn't build them, and with `-Dtests=auto` (the default)
  they are silently left out when a dependency is missing; `-Dtests=enabled` makes that an error.
- Linux build of cocoaui: `-Dcocoaui_gtk3` (built by default when its dependencies are found; `enabled` makes a missing
  one an error) and/or `-Dcocoaui_gtk4=enabled` (two separate plugins, built from the same sources with
  `-DCR_GTK=3|4`); a change in `plugins/cocoaui` must build for both. Changes in
  `external/ApeKitten` are made and tested in that repository first (`make test-all` there runs both backends, see its
  `docs/DEVELOPMENT.md`), and the submodule pointer is bumped in a separate commit.
  The Linux CI builds (`scripts/static_build_meson.sh`) build `ddb_gui_cocoaui_GTK3` from GTK 3.24 in the `gtk-3.24`
  folder of the static-deps of the architecture (`static-deps/lib-x86-64` or `lib-aarch64`), never from system packages;
  without that folder the plugin is skipped (an error when `CI` is set). It needs a clang that emits `objc_msgSend` for `-fobjc-runtime=gnustep-2.0` (18 is verified, Ubuntu
  20.04's 10 and 12 are not: `meson setup` checks for that).
- Unit tests are mostly GoogleTest (`TEST(SuiteName, case_name_expectation)`, e.g. `read_wrap_success`) in
  `Tests/*Tests.cpp`. They use the fake plugins `Tests/fakein.c`/`fakeout.c` and the bootstrap in `testbootstrap.c`.
  A new `Tests/*Tests.cpp` or `*.c` file is picked up by `Tests/meson.build` (sources under test from other folders may
  have to be added there); add new test files to the Xcode `Tests` target too.
- Xcode runs GoogleTest cases through `Tests/GoogleTestRunner/GTMGoogleTestRunner.mm`, which makes an XCTest class for each
  suite when the tests start. So they are chosen like XCTest cases: `xcodebuild test … -only-testing:Tests/PlaylistTests`,
  or `-only-testing:Tests/PlaylistTests/test_name` for a single one (`-skip-testing` too). In names of tests with
  parameters `/` is replaced with `_`. A GoogleTest filter works as well: `TEST_RUNNER_GTEST_FILTER='Playlist*' xcodebuild
  test …`; it doesn't affect the XCTest cases.
- `xcodebuild` reports success when `-only-testing` matches nothing, for example because of a typing error. Check in the
  output that tests were run.
- Prefer adding a regression test in `Tests/` for core and parser fixes (junklib, cueutil, tf, playlist, m3u, mp3parser, ...).

## Translations

- After changing translatable strings, the files generated from the sources are updated with targets of a Meson build
  folder (with `nls` on), which write into the source folder:
  - `meson compile -C build deadbeef-sources`: `translation/plugins.c` and the file list `po/POTFILES.in` (needs perl
    with `File::Find::Rule` and `HTML::Entities`). Never edit these by hand; `meson test -C build potfiles` fails when
    the list is stale.
  - `meson compile -C build deadbeef-pot`: `po/deadbeef.pot`.
  - `meson compile -C build deadbeef-update-po`: `po/deadbeef.pot`, merged into every `po/*.po`.
- Never edit `po/*.po` by hand. Use the `translate` skill ([.claude/skills/translate/SKILL.md](../.claude/skills/translate/SKILL.md)),
  which drives `scripts/po_tool.py` (`stats`, `todo`, `grep`, `apply`, `check`) and the per-language terminology files in
  `docs/translation/terminology/` (`en.md` is the source list; `uk.md` is the reference example).
- Keep UI terms consistent: when a term is added or changed in `en.md`, update every language's terminology file.

## Git conventions

- Commit subject: `<area>: <lowercase summary>`, where the area is a plugin or core module name (`junklib:`, `cocoaui:`,
  `gtkui:`, `mp4:`, `osx:`, `build:`, `streamer:`). Append `(fixes #NNNN)` when closing an issue. Short single-line subjects.
- The default branch is `master`. Big changes should be discussed first (see `CONTRIBUTING.md`).
- Don't commit build folders (`build/`, `static/`, `portable/`), `static-deps/`, `.DS_Store`, or vim `*.un~` files.

## Writing the ChangeLog

The `ChangeLog` file has one `version X.Y.Z` section per release, with tab-indented one-line entries, `Fixed:` entries
first and then `Added:` entries. To generate a section, read all commits from the previous release tag to `HEAD`
(`git log --format='%an | %s' <tag>..HEAD`) and follow these rules:

- One line per entry. Group commits that work on the same feature or bug into a single entry.
- Within `Fixed:` and `Added:` groups, order entries chronologically, oldest first.
- Skip internal developer changes: `CLAUDE.md`, CI, build system and dependency updates (googletest, ffmpeg, ...),
  compiler/IDE compatibility fixes, refactorings, and test-only changes.
- Skip commits that only backport a feature to cocoaui. A real bug fix inside such a commit still gets an entry.
- Mention the UI in the entry text without parentheses (`... in GTKUI`, `... in CocoaUI`). If a feature ends up in both
  UIs, write a single entry and don't mention either UI.
- Credit the commit author in parentheses at the end of the entry (`(Nick Shaforostoff)`). Don't credit commits authored
  by the project owner (Oleksiy Yakovenko). If the author isn't clear from the commit, don't guess.
