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
#include "trkproperties_write.h"

extern DB_functions_t *deadbeef;

// The paths of the files. Tracks with the same file have the same pointer, because equal metadata values are stored once.
static const char **
_uris_of_tracks (DB_playItem_t **tracks, int numtracks) {
    const char **uris = calloc (numtracks + 1, sizeof (const char *));
    deadbeef->pl_lock ();
    for (int t = 0; t < numtracks; t++) {
        uris[t] = deadbeef->pl_find_meta_raw (tracks[t], ":URI");
    }
    deadbeef->pl_unlock ();
    return uris;
}

static int
_compare_pointers (const void *a, const void *b) {
    const char *p = *(const char *const *)a;
    const char *q = *(const char *const *)b;
    return (p > q) - (p < q);
}

static const char *
_file_name (const char *path) {
    const char *name = path;
    for (const char *p = path; *p; p++) {
#ifdef _WIN32
        if (*p == '\\') {
            name = p + 1;
        }
#endif
        if (*p == '/') {
            name = p + 1;
        }
    }
    return name;
}

void
trkproperties_leave_out_shared_cue_files (
    DB_playItem_t **orig_tracks,
    int numtracks,
    trkproperties_write_result_t *results) {
    char *shared = calloc (numtracks + 1, 1);
    if (trkproperties_find_shared_cue_tracks (orig_tracks, numtracks, shared) > 0) {
        trkproperties_log_shared_cue_files (orig_tracks, numtracks, shared);
    }
    for (int t = 0; t < numtracks; t++) {
        results[t] = shared[t] ? TRKPROPERTIES_SHARED_CUE_FILE : TRKPROPERTIES_WRITTEN;
    }
    free (shared);
}

void
trkproperties_write_tags (
    DB_playItem_t **tracks,
    int numtracks,
    trkproperties_write_result_t *results,
    int (*will_write) (DB_playItem_t *track, void *user_data),
    void *user_data) {
    int cancelled = 0;
    int failed = 0;
    for (int t = 0; t < numtracks; t++) {
        if (results[t] == TRKPROPERTIES_SHARED_CUE_FILE) {
            continue;
        }
        results[t] = TRKPROPERTIES_WRITTEN;
        int has_decoder = trkproperties_decoder_of_track (tracks[t]) != NULL;
        if (has_decoder && (deadbeef->pl_get_item_flags (tracks[t]) & DDB_IS_SUBTRACK)) {
            continue;
        }
        if (cancelled || (has_decoder && !will_write (tracks[t], user_data))) {
            cancelled = 1;
            results[t] = TRKPROPERTIES_LEFT_OUT;
            continue;
        }
        if (trkproperties_write_track (tracks[t]) != 0) {
            results[t] = TRKPROPERTIES_FAILED;
            failed = 1;
        }
    }

    if (!cancelled && !failed) {
        return;
    }

    // The subtracks have the result of their file
    const char **uris = _uris_of_tracks (tracks, numtracks);
    for (int t = 0; t < numtracks; t++) {
        if (results[t] != TRKPROPERTIES_WRITTEN || !(deadbeef->pl_get_item_flags (tracks[t]) & DDB_IS_SUBTRACK)) {
            continue;
        }
        for (int i = 0; i < numtracks; i++) {
            if ((results[i] == TRKPROPERTIES_FAILED || results[i] == TRKPROPERTIES_LEFT_OUT) && uris[i] == uris[t]) {
                results[t] = results[i];
                break;
            }
        }
    }
    free (uris);
}

int
trkproperties_update_written_tracks (
    DB_playItem_t **orig_tracks,
    DB_playItem_t **tracks,
    int numtracks,
    const trkproperties_write_result_t *results) {
    int not_written = 0;
    DB_playItem_t **written = calloc (numtracks + 1, sizeof (DB_playItem_t *));
    int num_written = 0;

    deadbeef->pl_lock ();

    for (int i = 0; i < numtracks; i++) {
        if (results[i] == TRKPROPERTIES_WRITTEN) {
            trkproperties_copy_written_track (orig_tracks[i], tracks[i]);
            written[num_written++] = orig_tracks[i];
        }
        else if (results[i] == TRKPROPERTIES_SHARED_CUE_FILE) {
            trkproperties_copy_written_track (tracks[i], orig_tracks[i]);
        }
        else {
            not_written++;
        }
    }
    trkproperties_mark_playlists_modified (written, num_written);

    deadbeef->pl_unlock ();
    free (written);

    return not_written;
}

char *
trkproperties_failed_file_names (
    DB_playItem_t **tracks,
    int numtracks,
    const trkproperties_write_result_t *results,
    int max_names,
    int *count) {
    // Only the files which failed (they have a path)
    const char **uris = _uris_of_tracks (tracks, numtracks);
    int num_failed = 0;
    for (int t = 0; t < numtracks; t++) {
        if (results[t] == TRKPROPERTIES_FAILED) {
            uris[num_failed++] = uris[t];
        }
    }

    char *names = calloc (1, 1);
    size_t length = 0;
    int num_names = 0;
    for (int i = 0; i < num_failed && num_names < max_names; i++) {
        int is_known = 0;
        for (int j = 0; j < i && !is_known; j++) {
            is_known = uris[j] == uris[i];
        }
        if (is_known) {
            continue;
        }
        const char *name = _file_name (uris[i]);
        size_t name_length = strlen (name);
        names = realloc (names, length + 1 + name_length + 1);
        if (num_names > 0) {
            names[length++] = '\n';
        }
        memcpy (names + length, name, name_length + 1);
        length += name_length;
        num_names++;
    }

    qsort (uris, num_failed, sizeof (const char *), _compare_pointers);
    *count = 0;
    for (int i = 0; i < num_failed; i++) {
        *count += i == 0 || uris[i] != uris[i - 1];
    }
    free (uris);
    return names;
}
