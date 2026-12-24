/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2026 Oleksiy Yakovenko and other contributors

    This software is provided 'as-is', without any express or implied
    warranty.  In no event will the authors be held liable for any damages
    arising from the use of this software.

    Permission is granted to anyone to use this software for any purpose,
    including commercial applications, and to alter it and redistribute it
    freely, subject to the following restrictions:

    1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.

    2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

// An example of a plugin with translated texts: a setting, a menu item and a message. See README.md.

#include <stdio.h>
#include <stdlib.h>
#include <deadbeef/deadbeef.h>
#include "tinytext.h"

#ifdef __APPLE__
#    include <CoreFoundation/CoreFoundation.h>
#endif

static DB_functions_t *deadbeef;
static DB_misc_t plugin;

// Made from po/*.po during the build
extern const tinytext_table_t plugin_translations[];

static void
load_translations (void) {
    // Empty: the language of the environment. The player puts the language of its preferences there, as LANGUAGE.
    char languages[500] = "";
#ifdef __APPLE__
    // Apps on macOS don't get the language of the system in the environment
    if (!getenv ("LANGUAGE")) {
        CFArrayRef list = CFLocaleCopyPreferredLanguages ();
        CFStringRef joined = CFStringCreateByCombiningStrings (NULL, list, CFSTR (":"));
        if (!CFStringGetCString (joined, languages, sizeof (languages), kCFStringEncodingUTF8)) {
            languages[0] = 0;
        }
        CFRelease (joined);
        CFRelease (list);
    }
#endif
    tinytext_init_table (plugin_translations, languages);
}

static int
say_hello (DB_plugin_action_t *action, ddb_action_context_t ctx) {
    int count = deadbeef->conf_get_int ("localized_ui_plugin.count", 1);
    deadbeef->log (P_("%d greeting from the example plugin\n", "%d greetings from the example plugin\n", count), count);
    return 0;
}

static char action_title[200];

static DB_plugin_action_t hello_action = {
    .title = action_title,
    .name = "localized_ui_plugin_hello",
    .flags = DB_ACTION_COMMON | DB_ACTION_ADD_MENU,
    .callback2 = say_hello,
};

static DB_plugin_action_t *
get_actions (DB_playItem_t *it) {
    // "Edit" is a menu of the player, which translates it: it stays in English here
    snprintf (action_title, sizeof (action_title), "Edit/%s", _("Say Hello"));
    return &hello_action;
}

static char config_dialog[500];

static DB_misc_t plugin = {
    DDB_REQUIRE_API_VERSION (1, 10)
    .plugin.type = DB_PLUGIN_MISC,
    .plugin.version_major = 1,
    .plugin.version_minor = 0,
    .plugin.id = "localized_ui_plugin",
    .plugin.name = "Localized UI example",
    .plugin.descr = "An example of a plugin with translated texts",
    .plugin.copyright = "zlib license",
    .plugin.website = "http://deadbeef.sf.net",
    .plugin.configdialog = config_dialog,
    .plugin.get_actions = get_actions,
};

DB_plugin_t *
localized_ui_plugin_load (DB_functions_t *api) {
    deadbeef = api;
    load_translations ();
    snprintf (config_dialog, sizeof (config_dialog),
        "property \"%s\" spinbtn[1,10,1] localized_ui_plugin.count 1;\n",
        // TRANSLATORS: don't use the character " here
        _("Number of greetings"));
    return DB_PLUGIN (&plugin);
}
