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

// The names of scriptable items as the user interface shows them: the names of built-in items are translated, those given
// by the user are not. The name itself stays in English, since it is saved in the configuration, and items are found by it.
//
// For the user interface plugins only, which use the tinytext library. In Objective-C, import Localization.h first.

#ifndef scriptable_localized_h
#define scriptable_localized_h

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../localization.h"
#include "scriptable.h"

/// The shown name of an item of the list, which has this name.
static inline const char *
scriptableLocalizedNameInList (scriptableItem_t *list, const char *name) {
    const char *listName = list != NULL ? scriptableItemPropertyValueForKey (list, "name") : NULL;
    if (name == NULL || listName == NULL || strcmp (listName, "Medialib Query Presets")) {
        return name;
    }
    if (!strcmp (name, "Albums")) {
        return C_("Media library preset", "Albums");
    }
    if (!strcmp (name, "Artists")) {
        return _("Artists");
    }
    if (!strcmp (name, "Genres")) {
        return _("Genres");
    }
    if (!strcmp (name, "Folders")) {
        return _("Folders");
    }
    return name;
}

/// The shown name of an entry in the menu which adds an item to the list.
static inline const char *
scriptableLocalizedFactoryItemName (scriptableItem_t *list, const char *name) {
    if (!strcmp (name, "New")) {
        return _("New");
    }
    return scriptableLocalizedNameInList (list, name);
}

/// The shown name of the item, without the prefix of built-in items. Can be NULL.
static inline const char *
scriptableItemLocalizedName (scriptableItem_t *item) {
    const char *name = scriptableItemPropertyValueForKey (item, "name");
    if (name == NULL) {
        return NULL;
    }
    if (!strcmp (name, "Medialib Query Presets")) {
        return _("Media Library Presets");
    }
    if (!strcmp (name, "DSP Presets")) {
        return _("DSP Presets");
    }
    if (!strcmp (name, "Encoder Presets")) {
        return _("Encoder Presets");
    }
    return scriptableLocalizedNameInList (scriptableItemParent (item), name);
}

/// As scriptableItemFormattedName, but translated. The caller frees the result, which can be NULL.
static inline char *
scriptableItemLocalizedFormattedName (scriptableItem_t *item) {
    char *formatted = scriptableItemFormattedName (item);
    const char *name = scriptableItemLocalizedName (item);
    if (formatted == NULL || name == NULL) {
        return formatted;
    }

    int isBuiltIn = !strncmp (formatted, "[Built-in] ", 11)
        && strcmp (formatted, scriptableItemPropertyValueForKey (item, "name"));
    free (formatted);
    if (!isBuiltIn) {
        return strdup (name);
    }

    size_t size = strlen (name) + 1000;
    char *text = calloc (1, size);
    snprintf (text, size, _("[Built-in] %s"), name);
    return text;
}

#endif /* scriptable_localized_h */
