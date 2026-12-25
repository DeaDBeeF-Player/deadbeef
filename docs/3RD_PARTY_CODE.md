# First-party vs third-party code

Treat as **third-party (don't restyle or refactor; make only minimal, targeted fixes when really required)**:
- Everything in `external/` (`googletest`, `jansson`, `mp4p`, `apbuild`, `ddb_output_pw`, `ddb_dsp_libretro`,
  `libresidfp`, `libsidplayfp`, `wcwidth`). Submodules are listed in `.gitmodules`; changes there belong in their
  own repos. `external/libsidplayfp` is DeaDBeeF's fork (used by `plugins/sid`), with nested submodules (`exsid-driver`,
  `usbsid-driver`; neither is built by DeaDBeeF). `external/libresidfp` is DeaDBeeF's fork of the reSIDfp engine used
  by the libsidplayfp residfp builder in `plugins/sid`. Mark DeaDBeeF changes in both with `+deadbeef` comments.
  Both forks also commit generated files (assembled `.bin` files, headers generated from `.in` templates), so that the
  builds don't need `xa` or the libraries' `configure`; regenerate them when updating to a new upstream version.
  Not third-party: `external/tinytext`, DeaDBeeF's own localization library in a repository of its own (MIT license,
  with its own rules in its `AGENTS.md`). It must not refer to DeaDBeeF, since other programs use it too.
- `osx/deps/` (submodule), `static-deps/` (downloaded prebuilt libs).
- `src/md5/`, `src/ConvertUTF/`.
- Library subdirectories bundled inside plugins (the complete list of tracked third-party subfolders under `plugins/`):
  - `plugins/adplug/adplug`
  - `plugins/adplug/libbinio`
  - `plugins/dca/libdca`
  - `plugins/dumb/dumb-kode54`
  - `plugins/fdk/FDK`
  - `plugins/fdk/documentation`
  - `plugins/fdk/libAACdec`
  - `plugins/fdk/libAACenc`
  - `plugins/fdk/libArithCoding`
  - `plugins/fdk/libDRCdec`
  - `plugins/fdk/libFDK`
  - `plugins/fdk/libMpegTPDec`
  - `plugins/fdk/libMpegTPEnc`
  - `plugins/fdk/libPCMutils`
  - `plugins/fdk/libSACdec`
  - `plugins/fdk/libSACenc`
  - `plugins/fdk/libSBRdec`
  - `plugins/fdk/libSBRenc`
  - `plugins/fdk/libSYS`
  - `plugins/fdk/win32`
  - `plugins/gme/game-music-emu-0.6pre`
  - `plugins/mms/libmms`
  - `plugins/musepack/mpc`
  - `plugins/psf/aosdk`
  - `plugins/rg_scanner/ebur128`
  - `plugins/sc68/libsc68`
  - `plugins/shn/libshn`
  - `plugins/soundtouch/soundtouch`
  - `plugins/supereq/libsupereq` (SuperEQ by Naoki Shibata and Ooura FFT, heavily modified by DeaDBeeF; edits are OK but keep them careful)
  - `plugins/tta/libtta`
  - `plugins/v2m/v2`
  - `plugins/vtx/libayemu`
  - `plugins/wildmidi/include`
  - `plugins/wildmidi/src`
  - `plugins/wma/libasf`
  - `plugins/wma/libwma`

  Plugin subfolders **not** on this list are 1st-party: everything under `plugins/cocoaui/` and `plugins/gtkui/`,
  and `plugins/converter/convpresets*` (preset data).

How to tell, in general:
- A file header that says *"This file is part of Deadbeef Player source code"* / *"Copyright (C) ... Oleksiy Yakovenko"*,
  or the Xcode-style header *"Created by Oleksiy Yakovenko"*, means 1st-party. Other copyright holders and upstream
  library layouts (own `COPYING`, `README`, `include/`, `src/`, versioned dir names) mean third-party.
- In a plugin dir, the top-level glue files (`plugin.c`, `<name>.c`, `*wrap.cpp`, etc.) are usually 1st-party, and the
  nested library subdirectory is third-party.
- If unsure, check `git log` for the file and its license header before modifying it.
