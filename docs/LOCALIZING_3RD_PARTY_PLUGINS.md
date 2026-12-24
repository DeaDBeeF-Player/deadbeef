# Localizing 3rd-party plugins

This document is for authors of plugins which are not a part of DeaDBeeF. It shows how to translate the texts of your own
plugin: its settings, menu items and messages.

DeaDBeeF translates its texts with [tinytext](https://github.com/DeaDBeeF-Player/tinytext), a small C library which
replaces gettext. You can use it in your plugin too. You compile it into the plugin together with the translations, so
there is still only one file to install, and nothing to link with.

The translations themselves are normal `.po` files, so you can edit them with Poedit, Weblate or any other tool for
gettext.

**The sample code is in [examples/localized_ui_plugin](../examples/localized_ui_plugin)**: a complete, very small plugin
with a `Makefile` and a Meson build file. Its [README](../examples/localized_ui_plugin/README.md) describes how to build
and distribute it, and how to start your own plugin from it. The code below is from there.

> **Does your plugin call `dgettext ("deadbeef", ...)`?** Versions after 1.10.4 don't use gettext anymore, so this no
> longer translates anything reliably. See [Moving from gettext](#moving-from-gettext).

## What you need

- The tools of gettext: `xgettext`, `msginit`, `msgmerge` and `msgfmt`. Only you need them, not your users. Install the
  package `gettext` of your distribution, Homebrew or MSYS2.
- Python 3.
- The sources of tinytext, for example as a submodule of your repository:

```sh
git submodule add https://github.com/DeaDBeeF-Player/tinytext.git
```

## 1. Mark the texts

Include `tinytext.h`, and put the texts which the user sees into these macros:

```c
#include "tinytext.h"

_("Say Hello")                              // a normal text
C_("counter", "Total")                      // a text with a context
P_("%d greeting", "%d greetings", count)    // singular and plural
N_("Total")                                 // only marks the text
```

- Write the texts in English. The English text is also what the user sees when there is no translation.
- Use `C_` for short texts which are ambiguous. "Total" or "Open" may need different translations in different places,
  and the context tells the translator which one it is.
- `P_` returns the format string, so you still pass the number to `printf`:
  `printf (P_("%d greeting", "%d greetings", count), count);`
- `N_` is for places where C doesn't allow a function call, such as a static array. Call `_()` on the text when you use
  it.
- Don't put a sentence together from pieces. The order of words is different in other languages. Use a whole sentence
  with `%s` in it.
- Don't translate names of settings (`localized_ui_plugin.count`), ids, or debug output.

## 2. Load the translations

Do it in the load function of the plugin. The player has already set the language at this point.

```c
// Made from po/*.po during the build
extern const tinytext_table_t plugin_translations[];

DB_plugin_t *
localized_ui_plugin_load (DB_functions_t *api) {
    deadbeef = api;
    tinytext_init_table (plugin_translations, NULL);
    return DB_PLUGIN (&plugin);
}
```

`NULL` means "take the language from the environment". When the user chooses a language in the preferences of the player,
the player puts it into the variable `LANGUAGE`, so your plugin follows that choice. Otherwise it is the language of the
system.

**On macOS this is not enough:** apps don't get the language of the system in the environment. Ask the system for it when
`LANGUAGE` is not set, and pass the list in place of `NULL`. See `load_translations` in
[localized_ui_plugin.c](../examples/localized_ui_plugin/localized_ui_plugin.c), which works on all systems.

## 3. Texts which the player shows for you

The player doesn't know your translations, so give it texts which are already translated.

### Settings

`configdialog` is one string with a syntax of its own. Don't translate it as a whole: a translator could break it. Build
it from the translated labels in the load function, after the translations are loaded:

```c
static char config_dialog[500]; // plugin.configdialog points here

snprintf (config_dialog, sizeof (config_dialog),
    "property \"%s\" spinbtn[1,10,1] localized_ui_plugin.count 1;\n",
    // TRANSLATORS: don't use the character " here
    _("Number of greetings"));
```

The buffer must be static, since the player reads it later. Make it large enough: translations are often longer than the
English text.

A `"` in a translation would end the label too early. A comment which starts with `TRANSLATORS:`, on the line before the
text, is copied into the `.po` files.

The names of the choices in a `select[]` are texts too. Insert them in the same way.

### Menu items

Translate the titles of your actions in `get_actions`:

```c
static char action_title[200]; // hello_action.title points here

static DB_plugin_action_t *
get_actions (DB_playItem_t *it) {
    // "Edit" is a menu of the player, which translates it: it stays in English here
    snprintf (action_title, sizeof (action_title), "Edit/%s", _("Say Hello"));
    return &hello_action;
}
```

- The menus of the player (`File`, `Edit` and so on) must stay in English in the title. The player finds the menu by this
  name, and translates it itself.
- A `/` in a title starts a submenu. If a translation needs the character itself, it has to be written as `\/`.
- Never translate the `name` of the action: keyboard shortcuts are saved with it.

### Name and description

The player shows `plugin.name` and `plugin.descr` as they are. Leave the name in English. You can translate the
description if you like, by setting it in the load function.

## 4. Make the .po files

In the example, `make update-po` runs the first and the third command below.

First collect all marked texts in a template:

```sh
xgettext --from-code=UTF-8 --keyword=_ --keyword=N_ --keyword=C_:1c,2 --keyword=P_:1,2 \
    --add-comments=TRANSLATORS: --package-name=myplugin -o myplugin.pot myplugin.c
```

Then make a file for each new language, named after it: `de.po`, `pt_BR.po`, `zh_CN.po`.

```sh
mkdir -p po
msginit --no-translator -l de -i myplugin.pot -o po/de.po
```

**Check the header of the new file:** `msginit` may write `charset=ASCII` there. Change it to `charset=UTF-8`. tinytext
only supports UTF-8.

Now translate the file. When the texts in your code change, run the same `xgettext` command again, and update every
language:

```sh
msgmerge --update --backup=none po/de.po myplugin.pot
```

`msgmerge` marks a translation as `fuzzy` when it had to guess. These are not used until somebody checks them and removes
the mark.

Before a release, look for mistakes such as a wrong `%d`:

```sh
msgfmt --check --statistics -o /dev/null po/de.po
```

## 5. Build the plugin

Turn the `.po` files into a C file, and compile it with the plugin and with tinytext:

```sh
python3 tinytext/tools/tinytext_table.py --name plugin_translations -o translations.c po/*.po

gcc -std=c99 -shared -fPIC -O2 -DTINYTEXT_STATIC -Itinytext/src -o myplugin.so \
    myplugin.c translations.c tinytext/src/*.c
```

- **`-DTINYTEXT_STATIC` is important**, and all the files need it. It hides the functions of tinytext inside your plugin.
  The player and other plugins have copies of tinytext too, with other translations.
- **macOS:** name the output `myplugin.dylib`, and add `-framework CoreFoundation`.
- **Windows:** name the output `myplugin.dll`, and leave out `-fPIC`. Use the UCRT64 environment of MSYS2, as the player
  does. A plugin which is built with another C runtime may not see the language which was chosen in the player.

`translations.c` is generated, so don't edit it. If people without gettext should be able to build your plugin, add
`--optional` to the first command: without `msgfmt` it then prints a warning, and the plugin is built in English.

The [Makefile](../examples/localized_ui_plugin/Makefile) and the
[meson.build](../examples/localized_ui_plugin/meson.build) of the example do all this on the three systems.

## 6. Try it

Copy the plugin to the plugin folder of the user (the README of the example lists it for each system), and start the
player in another language:

```sh
LANGUAGE=de deadbeef
```

A language which is chosen in the preferences of the player wins over the variable. Changing it there takes effect after
a restart.

If the texts stay in English:

- Is the language in `translations.c`? Look for `{ "de",` at the end of the file.
- Is the translation marked as `fuzzy` in the `.po` file?
- Is the text used before the translations were loaded?
- Did the text in the code change after the last `msgmerge`? It must be exactly the same in both.
- Is `LANG` or `LC_ALL` set to `C`? Then `LANGUAGE` is ignored, as in gettext.

## Using .mo files instead

You can also ship the translations as files, for example if a Linux distribution packages them separately. Then you don't
need the generated C file. Compile the `.po` files into this structure, next to the plugin:

```
myplugin.so
myplugin/locale/de/LC_MESSAGES/myplugin.mo
```

```sh
mkdir -p myplugin/locale/de/LC_MESSAGES
msgfmt -o myplugin/locale/de/LC_MESSAGES/myplugin.mo po/de.po
```

Load them in the `start` function of the plugin, and build `configdialog` after that. In the load function, the player
doesn't know the path of the plugin yet.

```c
static int
myplugin_start (void) {
    // "/some/folder/myplugin.so" -> "/some/folder/myplugin/locale"
    char localedir[4096];
    snprintf (localedir, sizeof (localedir), "%s", deadbeef->plug_get_path_for_plugin_ptr (&plugin.plugin));
    char *extension = strrchr (localedir, '.');
    if (extension) {
        snprintf (extension, sizeof (localedir) - (size_t)(extension - localedir), "/locale");
    }
    tinytext_init (localedir, "myplugin", NULL);
    return 0;
}
```

`plug_get_path_for_plugin_ptr` needs API 1.14 or newer. On macOS, pass the list of languages in place of `NULL`, as in
step 2.

## Moving from gettext

**If your plugin uses the translations of the player**, with `dgettext ("deadbeef", ...)` or `dgettext (PACKAGE, ...)`:
the player used to load them with gettext, and doesn't anymore. The plugin needs its own `.po` files now. You can copy
the translations of texts which the player has too from [its `.po` files](../po).

**If your plugin has its own translations**, loaded with `bindtextdomain` and `dgettext ("myplugin", ...)`, nothing has
changed, and you can keep them. To use tinytext instead, keep your `.po` files (they must be in UTF-8), and replace the
calls:

| gettext | tinytext |
|---|---|
| `bindtextdomain`, `bind_textdomain_codeset` | `tinytext_init_table` or `tinytext_init` |
| `dgettext ("myplugin", "Text")` | `_("Text")` |
| `dpgettext ("myplugin", "context", "Text")` | `C_("context", "Text")` |
| `dngettext ("myplugin", "%d track", "%d tracks", n)` | `P_("%d track", "%d tracks", n)` |

Then remove `libintl.h`, `glib/gi18n.h` and `glib/gi18n-lib.h` from your includes, since they define the same macros, and
`-lintl` from the linker flags.

A plugin with tinytext compiled in also works in older versions of DeaDBeeF: it doesn't depend on the player for its
translations.
