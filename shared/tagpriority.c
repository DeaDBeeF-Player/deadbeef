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


#include <string.h>
#include <strings.h>
#include "tagpriority.h"

// Fields of one group are taken from the same tag: a number and its total are one field in the tags, and "unsynced
// lyrics" is another name of "lyrics".
static const char *groups[][2] = {
    { "track", "numtracks" },
    { "disc", "numdiscs" },
    { "lyrics", "unsynced lyrics" },
};

#define NUM_GROUPS (sizeof (groups) / sizeof (groups[0]))

static int
_group_of_key (const char *key) {
    for (int i = 0; i < NUM_GROUPS; i++) {
        if (!strcasecmp (key, groups[i][0]) || !strcasecmp (key, groups[i][1])) {
            return i;
        }
    }
    return -1;
}

// Adds the fields of the tag which the track doesn't have yet
static void
_add_missing_fields (DB_functions_t *api, DB_playItem_t *it, DB_playItem_t *tag) {
    api->pl_lock ();
    // checked before adding, so that both fields of a group of this tag are added
    int has_group[NUM_GROUPS];
    for (int i = 0; i < NUM_GROUPS; i++) {
        has_group[i] = api->pl_meta_for_key (it, groups[i][0]) || api->pl_meta_for_key (it, groups[i][1]);
    }
    for (DB_metaInfo_t *meta = api->pl_get_metadata_head (tag); meta; meta = meta->next) {
        if (meta->key[0] == ':') {
            continue; // properties, see _copy_replaygain
        }
        int group = _group_of_key (meta->key);
        if (group >= 0 ? !has_group[group] : !api->pl_meta_for_key (it, meta->key)) {
            api->pl_append_meta_full (it, meta->key, meta->value, meta->valuesize);
        }
    }
    api->pl_set_item_flags (it, api->pl_get_item_flags (it) | api->pl_get_item_flags (tag));
    api->pl_unlock ();
}

static void
_copy_replaygain (DB_functions_t *api, DB_playItem_t *to, DB_playItem_t *from) {
    static const char prefix[] = ":REPLAYGAIN_";
    api->pl_lock ();
    for (DB_metaInfo_t *meta = api->pl_get_metadata_head (from); meta; meta = meta->next) {
        if (!strncasecmp (meta->key, prefix, sizeof (prefix) - 1)) {
            api->pl_replace_meta (to, meta->key, meta->value);
        }
    }
    api->pl_unlock ();
}

void
ddb_tags_add_missing (DB_functions_t *api, DB_playItem_t *it, DB_playItem_t *tag) {
    static const char prefix[] = ":REPLAYGAIN_";
    api->pl_lock ();
    for (DB_metaInfo_t *meta = api->pl_get_metadata_head (tag); meta; meta = meta->next) {
        if (!strncasecmp (meta->key, prefix, sizeof (prefix) - 1) && !api->pl_meta_for_key (it, meta->key)) {
            api->pl_replace_meta (it, meta->key, meta->value);
        }
    }
    _add_missing_fields (api, it, tag);
    api->pl_unlock ();
}

void
ddb_tags_read_by_priority (DB_functions_t *api, DB_playItem_t *it, DB_FILE *fp, int apev2_first) {
    DB_playItem_t *id3v2 = api->pl_item_alloc ();
    DB_playItem_t *apev2 = api->pl_item_alloc ();
    DB_playItem_t *id3v1 = api->pl_item_alloc ();

    api->junk_apev2_read (apev2, fp);
    // ReplayGain doesn't depend on the order: the values of APEv2 are replaced by the ones of ID3v2, except for those
    // of its RVA2 frames, which only fill in what is missing
    _copy_replaygain (api, id3v2, apev2);
    api->junk_id3v2_read (id3v2, fp);
    api->junk_id3v1_read (id3v1, fp);

    _copy_replaygain (api, it, id3v2);
    _add_missing_fields (api, it, apev2_first ? apev2 : id3v2);
    _add_missing_fields (api, it, apev2_first ? id3v2 : apev2);
    _add_missing_fields (api, it, id3v1);

    api->pl_item_unref (id3v2);
    api->pl_item_unref (apev2);
    api->pl_item_unref (id3v1);
}
