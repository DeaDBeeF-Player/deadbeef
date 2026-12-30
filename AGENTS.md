# DeaDBeeF — working notes for Claude

DeaDBeeF is a modular cross-platform audio player (Linux, macOS, Windows). The core is written in C,
and most features are plugins that use the C API in `include/deadbeef/deadbeef.h`. The main UI on all
platforms is CocoaUI (`plugins/cocoaui`), in Objective-C; on Linux and Windows it runs on ApeKitten (`external/ApeKitten`).
GTKUI (`plugins/gtkui`, GTK2/GTK3) is the other UI on Linux. The project has no Swift code; don't add Swift unless asked.

## Read these first

The rules in these documents are binding for agents working in this repository; follow them as if they were written here.

- [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md): folder structure of the repository and the build systems used on each platform.
- [docs/CODING_GUIDELINES.md](docs/CODING_GUIDELINES.md): coding style, license headers for new files, keeping all build systems in sync, tests and building, Git conventions, and writing the ChangeLog.
- [docs/3RD_PARTY_CODE.md](docs/3RD_PARTY_CODE.md): which code is third-party (bundled libraries, submodules, forks) and must only get minimal fixes, and how to tell 1st- from 3rd-party code.
- [docs/AGENT_WORKFLOW.md](docs/AGENT_WORKFLOW.md): the standing rules for any work in this repository: the backlog, cycles and batches of workers, scoped tests, one full suite after each batch, UI tests in the test machines at the end of a cycle, the shared test queue, merging and pushing, safety rules (Windows tests only on real Windows in a virtual machine, never under Wine; the test machines, no real deletes, private data), and how to report.
- [docs/WINDOWS_CROSS_TOOLS.md](docs/WINDOWS_CROSS_TOOLS.md): the sibling repository `../ddb-windows-cross` (reusable test queue, Windows cross-build and test machines): setup, commands, rules.
