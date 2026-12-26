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

#include <stdlib.h>
#include <string.h>
#include "../../shared/trkproperties_shared.h"
#include "trkproperties_edit.h"

int
trkproperties_is_edit_stored (int is_mult, const char *shown_value, const char *new_text) {
    // The edit of differing values starts with an empty text, so an empty result means that nothing was typed
    if (is_mult && !*new_text) {
        return 0;
    }
    return !shown_value || strcmp (shown_value, new_text) != 0;
}

char *
trkproperties_new_field_name (const char *typed_name) {
    typed_name += strspn (typed_name, " \t");
    char *name = strdup (typed_name);
    for (size_t len = strlen (name); len > 0 && strchr (" \t", name[len - 1]); len--) {
        name[len - 1] = 0;
    }
    if (!trkproperties_field_name_allowed (name)) {
        free (name);
        return NULL;
    }
    return name;
}
