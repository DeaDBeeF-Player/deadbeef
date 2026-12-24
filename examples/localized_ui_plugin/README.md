# Localized UI plugin

A very small plugin with translated texts: it adds "Say Hello" to the Edit menu, which writes a message to the log, and
has one setting. It shows how to build a plugin with its own translations, and how to distribute it.

The translations are compiled into the plugin with [tinytext](https://github.com/DeaDBeeF-Player/tinytext), so the
plugin is a single file. How it works, and how to add this to an existing plugin:
[docs/LOCALIZING_3RD_PARTY_PLUGINS.md](../../docs/LOCALIZING_3RD_PARTY_PLUGINS.md).

| File | |
|---|---|
| `localized_ui_plugin.c` | the plugin |
| `po/de.po` | the German translation |
| `Makefile` | the build with GNU make |
| `meson.build`, `meson.options` | the build with Meson |

## Build

You need a C compiler, Python 3, `msgfmt` (from gettext), and the sources of tinytext. In the source tree of DeaDBeeF
get them with `git submodule update --init external/tinytext`.

With make:

```sh
make
make install
```

Or with Meson:

```sh
meson setup build/meson
meson compile -C build/meson
meson install -C build/meson
```

Both install into the plugin folder of the user, so no administrator rights are needed:

| System | Folder |
|---|---|
| Linux | `~/.local/lib/deadbeef` |
| macOS | `~/Library/Application Support/Deadbeef/Plugins` |
| Windows | `%USERPROFILE%\AppData\Roaming\deadbeef\plugins` |

On Windows build in the UCRT64 environment of MSYS2: the player uses the same C runtime.

Then restart the player. To see the German texts, choose German in its preferences, or start it with `LANGUAGE=de`.

## Distribute

`make dist` puts the plugin into a zip archive, for example `build/localized_ui_plugin-1.0-Linux-x86_64.zip`. Users
unpack it into the folder from the table above. There are no other files to install: the translations and tinytext are
in the plugin, and gettext is only needed for the build.

- Build one archive for each system and processor. On macOS the plugin is built for both processors.
- On Linux, build on the oldest distribution which you want to support: the plugin does not load with an older C
  library than the one it was built with.

## Translate

After changing texts in the code, run `make update-po` and translate the new entries in `po/*.po`.

For a new language, for example French:

```sh
make update-po
msginit --no-translator -l fr -i build/localized_ui_plugin.pot -o po/fr.po
```

If the header of the new file has `charset=ASCII`, change it to `charset=UTF-8`. For Meson, also add the language to
`languages` in `meson.build`.

## Start your own plugin from it

1. Copy the folder, and add tinytext to your repository:
   `git submodule add https://github.com/DeaDBeeF-Player/tinytext.git`
2. Set the paths of tinytext and of the folder with `deadbeef/deadbeef.h` in the `Makefile` or in `meson.options`.
3. Rename the plugin everywhere. The function `localized_ui_plugin_load` must be named after the file of the plugin.
