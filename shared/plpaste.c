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

#include "plpaste.h"

extern DB_functions_t *deadbeef;

int
plt_paste_items (ddb_playlist_t *plt, ddb_playItem_t * const *items, size_t count) {
    if (plt == NULL || items == NULL || count == 0) {
        return 0;
    }

    if (deadbeef->plt_add_files_begin (plt, -1) < 0) {
        return 0;
    }

    deadbeef->pl_lock ();

    ddb_playItem_t *before = NULL;
    int first_selected_idx = -1;
    int idx = 0;
    for (ddb_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN); it != NULL; ) {
        if (deadbeef->pl_is_selected (it)) {
            before = it;
            first_selected_idx = idx;
            break;
        }
        ddb_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
        idx++;
    }

    ddb_playItem_t *prev = before != NULL ? deadbeef->pl_get_prev (before, PL_MAIN) : deadbeef->plt_get_tail_item (plt, PL_MAIN);
    ddb_playItem_t *after = prev;

    size_t inserted_count = 0;
    for (size_t i = 0; i < count; i++) {
        ddb_playItem_t *it = items[i];
        if (it == NULL) {
            continue;
        }
        ddb_playItem_t *copy = deadbeef->pl_item_alloc ();
        deadbeef->pl_item_copy (copy, it);
        deadbeef->plt_insert_item (plt, after, copy);
        deadbeef->pl_item_unref (copy);
        after = copy;
        inserted_count++;
    }

    if (prev != NULL) {
        deadbeef->pl_item_unref (prev);
    }
    if (before != NULL) {
        deadbeef->pl_item_unref (before);
    }

    if (inserted_count > 0) {
        deadbeef->plt_deselect_all (plt);
        if (first_selected_idx != -1) {
            deadbeef->plt_set_cursor (plt, PL_MAIN, (int)(first_selected_idx + inserted_count));
        }
        else {
            deadbeef->plt_set_cursor (plt, PL_MAIN, (int)(idx + inserted_count - 1));
        }
    }

    deadbeef->pl_unlock ();

    deadbeef->plt_add_files_end (plt, -1);

    return inserted_count > 0 ? 1 : 0;
}

void
plt_drop_items (
    ddb_playlist_t *to,
    ddb_playItem_t *before,
    ddb_playlist_t *from,
    uint32_t *indices,
    int count,
    int copy) {
    if (to == NULL || from == NULL) {
        return;
    }

    // Tracks from another playlist are added like files are, then the end of the addition applies autosort to them
    int adding = from != to && deadbeef->plt_add_files_begin (to, -1) == 0;

    if (copy) {
        deadbeef->plt_copy_items (to, PL_MAIN, from, before, indices, count);
    }
    else {
        deadbeef->plt_move_items (to, PL_MAIN, from, before, indices, count);
    }

    if (adding) {
        deadbeef->plt_add_files_end (to, -1);
    }
    // Files are being added already. Sorting the entire playlist needs no new tracks to be marked.
    else if (from != to && deadbeef->plt_find_meta_int (to, "autosort_enabled", 0) == 1) {
        deadbeef->plt_autosort (to);
    }
}
