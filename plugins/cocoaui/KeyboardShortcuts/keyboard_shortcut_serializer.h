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

#ifndef keyboard_shortcut_serializer_h
#define keyboard_shortcut_serializer_h

#include "keyboard_shortcuts.h"

// {"shortcuts": [
//     {"mac_action": "playAction:", "character": "p", "modifiers": ["super"]},
//     {"action": "seek_5s_fwd", "context": "main", "title": "Playback/Seek 5s Forward", "character": "f", "modifiers": []}
// ]}
//
// An entry with "mac_action" is a menu item whose shortcut differs from the default; "tag" tells apart the items with the
// same "mac_action". An entry with "action" is a plugin action: one which the user added, with or without a shortcut, or
// a menu item of a plugin. The title of the action is the one in English, to show it when the plugin is missing.

/// Returns the JSON of the menu items and of the added actions, to be freed with `free`
char *
ddb_keyboard_shortcuts_save (ddb_keyboard_shortcut_t *menu_root, ddb_keyboard_shortcut_t *added_root);

/// Sets the shortcuts of the menu items, and appends the other actions, and the entries which can't be used, to
/// `added_root`. Returns 0, or -1 if the string is no JSON of shortcuts.
int
ddb_keyboard_shortcuts_load (ddb_keyboard_shortcut_t *menu_root, ddb_keyboard_shortcut_t *added_root, const char *json_string);

/// Returns the added action, or NULL
ddb_keyboard_shortcut_t *
ddb_keyboard_shortcuts_find_action (ddb_keyboard_shortcut_t *added_root, const char *action, ddb_action_context_t context);

#endif /* keyboard_shortcut_serializer_h */
