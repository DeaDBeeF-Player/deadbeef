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

#ifndef keyboard_shortcuts_h
#define keyboard_shortcuts_h

#include <deadbeef/deadbeef.h>

struct ddb_keyboard_shortcut_s;
typedef struct ddb_keyboard_shortcut_s ddb_keyboard_shortcut_t;

typedef enum {
    ddb_keyboard_shortcut_modifiers_none = 0x00000000,
    ddb_keyboard_shortcut_modifiers_shift = 0x00000001,
    ddb_keyboard_shortcut_modifiers_option = 0x00000002,
    ddb_keyboard_shortcut_modifiers_control = 0x00000004,
    ddb_keyboard_shortcut_modifiers_super = 0x00000008,
    ddb_keyboard_shortcut_modifiers_fn = 0x00000010,
} ddb_keyboard_shortcut_modifiers_t;

// The shortcuts are in two trees. The one of the menus has the items of the main menu, with its submenus as parents.
// The other one is a flat list of the actions which the user added: they are in no menu. That list also keeps the
// stored entries which this version, or this platform, doesn't know (see `ddb_keyboard_shortcut_get_unknown_json`).

/// Creates a shortcut without a parent: the root of a tree. To be freed with `ddb_keyboard_shortcut_free`.
ddb_keyboard_shortcut_t *
ddb_keyboard_shortcut_alloc (void);

/// Frees the shortcut and its children. It must not have a parent.
void
ddb_keyboard_shortcut_free (ddb_keyboard_shortcut_t *shortcut);

ddb_keyboard_shortcut_t *
ddb_keyboard_shortcut_append (ddb_keyboard_shortcut_t *parent);

/// Removes the child from its parent, and frees it
void
ddb_keyboard_shortcut_remove (ddb_keyboard_shortcut_t *parent, ddb_keyboard_shortcut_t *child);

void
ddb_keyboard_shortcut_remove_children (ddb_keyboard_shortcut_t *parent);

ddb_keyboard_shortcut_t *
ddb_keyboard_shortcut_get_children (ddb_keyboard_shortcut_t *shortcut);

ddb_keyboard_shortcut_t *
ddb_keyboard_shortcut_get_next (ddb_keyboard_shortcut_t *shortcut);

const char *
ddb_keyboard_shortcut_get_title (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_title (ddb_keyboard_shortcut_t *shortcut, const char *title);

const char *
ddb_keyboard_shortcut_get_mac_action (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_mac_action (ddb_keyboard_shortcut_t *shortcut, const char *selector);

/// The tag of the menu item: tells apart the items which have the same `mac_action`. 0 if it has none.
int
ddb_keyboard_shortcut_get_mac_tag (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_mac_tag (ddb_keyboard_shortcut_t *shortcut, int tag);

/// The name of the plugin action (`DB_plugin_action_t.name`), or NULL.
/// Has a value for the actions which the user added, and for the items which plugins added to the main menu.
const char *
ddb_keyboard_shortcut_get_action (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_action (ddb_keyboard_shortcut_t *shortcut, const char *action);

/// What the action is applied to
ddb_action_context_t
ddb_keyboard_shortcut_get_action_context (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_action_context (ddb_keyboard_shortcut_t *shortcut, ddb_action_context_t context);

/// The stored entry, as it was read, if it is none that can be used; NULL for a usable shortcut.
/// Such an entry is not shown, and is written back as it is.
const char *
ddb_keyboard_shortcut_get_unknown_json (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_unknown_json (ddb_keyboard_shortcut_t *shortcut, const char *json);

const char *
ddb_keyboard_shortcut_get_key_character (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_key_character (ddb_keyboard_shortcut_t *shortcut, const char *character);

ddb_keyboard_shortcut_modifiers_t
ddb_keyboard_shortcut_get_key_modifiers (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_key_modifiers (ddb_keyboard_shortcut_t *shortcut, ddb_keyboard_shortcut_modifiers_t modifiers);

const char *
ddb_keyboard_shortcut_get_default_key_character (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_default_key_character (ddb_keyboard_shortcut_t *shortcut, const char *character);

ddb_keyboard_shortcut_modifiers_t
ddb_keyboard_shortcut_get_default_key_modifiers (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_set_default_key_modifiers (ddb_keyboard_shortcut_t *shortcut, ddb_keyboard_shortcut_modifiers_t modifiers);

/// Whether the shortcut of a menu item differs from the default. Actions which are in no menu have no default.
int
ddb_keyboard_shortcut_is_modified (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_for_each_recursive (ddb_keyboard_shortcut_t *item, void (^perform_block)(ddb_keyboard_shortcut_t *shortcut));

void
ddb_keyboard_shortcut_set_clear (ddb_keyboard_shortcut_t *shortcut);

void
ddb_keyboard_shortcut_reset_to_default (ddb_keyboard_shortcut_t *shortcut);

#endif /* keyboard_shortcuts_h */
