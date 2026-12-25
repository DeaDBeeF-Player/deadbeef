/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2024 Oleksiy Yakovenko and other contributors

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

#include <jansson.h>
#include <stdlib.h>
#include <string.h>
#include "keyboard_shortcut_serializer.h"

static const struct {
    const char *name;
    ddb_keyboard_shortcut_modifiers_t modifier;
} _modifier_names[] = {
    { "shift", ddb_keyboard_shortcut_modifiers_shift },     { "option", ddb_keyboard_shortcut_modifiers_option },
    { "control", ddb_keyboard_shortcut_modifiers_control }, { "super", ddb_keyboard_shortcut_modifiers_super },
    { "fn", ddb_keyboard_shortcut_modifiers_fn },
};

static const struct {
    const char *name;
    ddb_action_context_t context;
} _context_names[] = {
    { "main", DDB_ACTION_CTX_MAIN },
    { "selection", DDB_ACTION_CTX_SELECTION },
    { "playlist", DDB_ACTION_CTX_PLAYLIST },
    { "nowplaying", DDB_ACTION_CTX_NOWPLAYING },
};

#define COUNT(array) (sizeof (array) / sizeof ((array)[0]))

static const char *
_name_of_context (ddb_action_context_t context) {
    for (size_t i = 0; i < COUNT (_context_names); i++) {
        if (_context_names[i].context == context) {
            return _context_names[i].name;
        }
    }
    return NULL;
}

/// Returns the menu item for a stored "mac_action". Older versions stored no tag; of the items with the same action the
/// last one had the shortcut then.
static ddb_keyboard_shortcut_t *
_find_menu_item (ddb_keyboard_shortcut_t *menu_root, const char *mac_action, int has_tag, int tag) {
    __block ddb_keyboard_shortcut_t *result = NULL;
    ddb_keyboard_shortcut_for_each_recursive (menu_root, ^(ddb_keyboard_shortcut_t *shortcut) {
        const char *action = ddb_keyboard_shortcut_get_mac_action (shortcut);
        if (action == NULL || strcmp (action, mac_action)) {
            return;
        }
        if (!has_tag || ddb_keyboard_shortcut_get_mac_tag (shortcut) == tag) {
            result = shortcut;
        }
    });
    return result;
}

static ddb_keyboard_shortcut_t *
_find_menu_item_with_action (ddb_keyboard_shortcut_t *menu_root, const char *name) {
    __block ddb_keyboard_shortcut_t *result = NULL;
    ddb_keyboard_shortcut_for_each_recursive (menu_root, ^(ddb_keyboard_shortcut_t *shortcut) {
        const char *action = ddb_keyboard_shortcut_get_action (shortcut);
        if (result == NULL && action != NULL && !strcmp (action, name)) {
            result = shortcut;
        }
    });
    return result;
}

ddb_keyboard_shortcut_t *
ddb_keyboard_shortcuts_find_action (ddb_keyboard_shortcut_t *added_root, const char *action, ddb_action_context_t context) {
    ddb_keyboard_shortcut_t *shortcut = ddb_keyboard_shortcut_get_children (added_root);
    for (; shortcut != NULL; shortcut = ddb_keyboard_shortcut_get_next (shortcut)) {
        const char *name = ddb_keyboard_shortcut_get_action (shortcut);
        if (name != NULL && !strcmp (name, action) && ddb_keyboard_shortcut_get_action_context (shortcut) == context) {
            return shortcut;
        }
    }
    return NULL;
}

/// Returns 0, or -1 if there is something which can't be used
static int
_load_modifiers (json_t *array, ddb_keyboard_shortcut_modifiers_t *result) {
    *result = 0;
    if (array == NULL) {
        return 0;
    }
    if (!json_is_array (array)) {
        return -1;
    }
    size_t count = json_array_size (array);
    for (size_t index = 0; index < count; index++) {
        const char *name = json_string_value (json_array_get (array, index));
        size_t i = 0;
        while (i < COUNT (_modifier_names) && (name == NULL || strcasecmp (name, _modifier_names[i].name))) {
            i++;
        }
        if (i == COUNT (_modifier_names)) {
            return -1;
        }
        *result |= _modifier_names[i].modifier;
    }
    return 0;
}

/// Returns the shortcut to which the entry belongs, or NULL
static ddb_keyboard_shortcut_t *
_shortcut_of_entry (ddb_keyboard_shortcut_t *menu_root, ddb_keyboard_shortcut_t *added_root, json_t *item) {
    const char *mac_action = json_string_value (json_object_get (item, "mac_action"));
    if (mac_action != NULL) {
        json_t *tag = json_object_get (item, "tag");
        return _find_menu_item (menu_root, mac_action, json_is_integer (tag), (int)json_integer_value (tag));
    }

    const char *action = json_string_value (json_object_get (item, "action"));
    if (action == NULL) {
        return NULL;
    }

    ddb_action_context_t context = DDB_ACTION_CTX_MAIN;
    json_t *context_name = json_object_get (item, "context");
    if (context_name != NULL) {
        size_t i = 0;
        while (i < COUNT (_context_names)
               && (!json_is_string (context_name)
                   || strcasecmp (json_string_value (context_name), _context_names[i].name))) {
            i++;
        }
        if (i == COUNT (_context_names)) {
            return NULL;
        }
        context = _context_names[i].context;
    }

    if (context == DDB_ACTION_CTX_MAIN) {
        ddb_keyboard_shortcut_t *menu_item = _find_menu_item_with_action (menu_root, action);
        if (menu_item != NULL) {
            return menu_item;
        }
    }

    ddb_keyboard_shortcut_t *shortcut = ddb_keyboard_shortcuts_find_action (added_root, action, context);
    if (shortcut == NULL) {
        shortcut = ddb_keyboard_shortcut_append (added_root);
        ddb_keyboard_shortcut_set_action (shortcut, action);
        ddb_keyboard_shortcut_set_action_context (shortcut, context);
        ddb_keyboard_shortcut_set_title (shortcut, json_string_value (json_object_get (item, "title")));
        ddb_keyboard_shortcut_set_clear (shortcut);
        ddb_keyboard_shortcut_set_default_key_character (shortcut, "");
    }
    return shortcut;
}

static int
_load_shortcut (ddb_keyboard_shortcut_t *menu_root, ddb_keyboard_shortcut_t *added_root, json_t *item) {
    json_t *key_character = json_object_get (item, "character");
    if (key_character != NULL && !json_is_string (key_character)) {
        return -1;
    }

    ddb_keyboard_shortcut_modifiers_t modifiers;
    if (_load_modifiers (json_object_get (item, "modifiers"), &modifiers) < 0) {
        return -1;
    }

    ddb_keyboard_shortcut_t *shortcut = _shortcut_of_entry (menu_root, added_root, item);
    if (shortcut == NULL) {
        return -1;
    }

    if (key_character != NULL) {
        ddb_keyboard_shortcut_set_key_character (shortcut, json_string_value (key_character));
    }
    ddb_keyboard_shortcut_set_key_modifiers (shortcut, modifiers);
    return 0;
}

static json_t *
_save_shortcut (ddb_keyboard_shortcut_t *shortcut) {
    json_t *item = json_object ();

    const char *action = ddb_keyboard_shortcut_get_action (shortcut);
    const char *mac_action = ddb_keyboard_shortcut_get_mac_action (shortcut);
    if (action != NULL) {
        json_object_set_new (item, "action", json_string (action));
        const char *context = _name_of_context (ddb_keyboard_shortcut_get_action_context (shortcut));
        if (context != NULL) {
            json_object_set_new (item, "context", json_string (context));
        }
        // (the title of a menu item is a translated one)
        const char *title = ddb_keyboard_shortcut_get_title (shortcut);
        if (mac_action == NULL && title != NULL) {
            json_object_set_new (item, "title", json_string (title));
        }
    }
    else {
        json_object_set_new (item, "mac_action", json_string (mac_action));
        int tag = ddb_keyboard_shortcut_get_mac_tag (shortcut);
        if (tag != 0) {
            json_object_set_new (item, "tag", json_integer (tag));
        }
    }

    const char *key_character = ddb_keyboard_shortcut_get_key_character (shortcut);
    if (key_character != NULL) {
        json_object_set_new (item, "character", json_string (key_character));
    }

    ddb_keyboard_shortcut_modifiers_t key_modifiers = ddb_keyboard_shortcut_get_key_modifiers (shortcut);
    if (key_modifiers != 0) {
        json_t *modifiers = json_array ();
        for (size_t i = 0; i < COUNT (_modifier_names); i++) {
            if (key_modifiers & _modifier_names[i].modifier) {
                json_array_append_new (modifiers, json_string (_modifier_names[i].name));
            }
        }
        json_object_set_new (item, "modifiers", modifiers);
    }

    return item;
}

char *
ddb_keyboard_shortcuts_save (ddb_keyboard_shortcut_t *menu_root, ddb_keyboard_shortcut_t *added_root) {
    json_t *array = json_array ();

    ddb_keyboard_shortcut_for_each_recursive (menu_root, ^(ddb_keyboard_shortcut_t *shortcut) {
        if (ddb_keyboard_shortcut_is_modified (shortcut)) {
            json_array_append_new (array, _save_shortcut (shortcut));
        }
    });

    ddb_keyboard_shortcut_t *shortcut = ddb_keyboard_shortcut_get_children (added_root);
    for (; shortcut != NULL; shortcut = ddb_keyboard_shortcut_get_next (shortcut)) {
        const char *unknown = ddb_keyboard_shortcut_get_unknown_json (shortcut);
        if (unknown != NULL) {
            json_array_append_new (array, json_loads (unknown, JSON_DECODE_ANY, NULL));
        }
        else {
            json_array_append_new (array, _save_shortcut (shortcut));
        }
    }

    json_t *json = json_object ();
    json_object_set_new (json, "shortcuts", array);
    char *result = json_dumps (json, 0);
    json_decref (json);
    return result;
}

int
ddb_keyboard_shortcuts_load (ddb_keyboard_shortcut_t *menu_root, ddb_keyboard_shortcut_t *added_root, const char *json_string) {
    json_error_t error;
    json_t *json = json_loads (json_string, 0, &error);
    json_t *shortcuts = json_object_get (json, "shortcuts");
    if (!json_is_array (shortcuts)) {
        json_decref (json);
        return -1;
    }

    size_t count = json_array_size (shortcuts);
    for (size_t index = 0; index < count; index++) {
        json_t *item = json_array_get (shortcuts, index);
        if (_load_shortcut (menu_root, added_root, item) < 0) {
            // For another version or platform, or for a plugin which is missing now: not to be lost
            char *unknown = json_dumps (item, JSON_ENCODE_ANY);
            if (unknown != NULL) {
                ddb_keyboard_shortcut_set_unknown_json (ddb_keyboard_shortcut_append (added_root), unknown);
                free (unknown);
            }
        }
    }

    json_decref (json);
    return 0;
}
