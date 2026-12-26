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

extern DB_functions_t *deadbeef;

int
trkproperties_is_edit_stored (int is_mult, const char *shown_value, const char *new_text) {
    // The edit of differing values starts with an empty text, so an empty result means that nothing was typed
    if (is_mult && !*new_text) {
        return 0;
    }
    return !shown_value || strcmp (shown_value, new_text) != 0;
}

char *
trkproperties_track_value (DB_playItem_t *track, const char *key) {
    deadbeef->pl_lock ();
    DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (track, key);
    size_t size = meta ? meta->valuesize : 0;
    // "; " instead of the zero after each value
    char *text = malloc (size * 2 + 1);
    char *out = text;
    for (size_t pos = 0; pos < size && meta->value[pos];) {
        size_t len = strlen (meta->value + pos);
        if (out > text) {
            memcpy (out, "; ", 2);
            out += 2;
        }
        memcpy (out, meta->value + pos, len);
        out += len;
        pos += len + 1;
    }
    *out = 0;
    deadbeef->pl_unlock ();
    return text;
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

char *
trkproperties_field_value (const char *key, DB_playItem_t **tracks, int numtracks, int *is_mult) {
    // Enough for the complete value of the first track: values are joined with "; " instead of the zero after each.
    // The other tracks have the same value, or the text is only a list to show.
    int size = 5000;
    if (numtracks > 0) {
        deadbeef->pl_lock ();
        DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (tracks[0], key);
        if (meta && meta->valuesize > size / 2) {
            size = meta->valuesize * 2;
        }
        deadbeef->pl_unlock ();
    }
    size += 10;
    char *value = malloc (size);
    *is_mult = trkproperties_get_field_value (value, size, key, tracks, numtracks);
    return value;
}
