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

#include <stddef.h>
#include "playlistfile.h"

// Adds the metadata of the loaded playlist (autosort settings and such) that plt doesn't have
static void
add_playlist_metadata (DB_functions_t *api, ddb_playlist_t *plt, ddb_playlist_t *loaded) {
    api->pl_lock ();
    for (DB_metaInfo_t *m = api->plt_get_metadata_head (loaded); m != NULL; m = m->next) {
        api->plt_add_meta (plt, m->key, m->value);
    }
    api->pl_unlock ();
}

void
gtkui_playlist_replace_with_loaded (
    DB_functions_t *api,
    ddb_playlist_t *plt,
    ddb_playlist_t *loaded,
    const char *fname,
    int success,
    const char *title) {
    api->plt_clear (plt);
    api->plt_move_all_items (plt, loaded, NULL);
    add_playlist_metadata (api, plt, loaded);
    if (title != NULL) {
        api->plt_set_title (plt, title);
    }
    // the last change, so that undo of the whole step restores it
    api->plt_set_file_path (plt, success ? fname : NULL);
}

void
gtkui_playlist_finish_loading (
    DB_functions_t *api,
    ddb_playlist_t *current,
    ddb_playlist_t *loaded,
    const char *fname,
    int success,
    const char *title,
    int rename_current,
    int open_new_tab) {
    if (!open_new_tab || api->plt_get_item_count (current, PL_MAIN) == 0) {
        gtkui_playlist_replace_with_loaded (
            api, current, loaded, fname, success, success && rename_current ? title : NULL);
        api->plt_save_config (current);
        return;
    }

    if (!success) {
        return;
    }
    int idx = api->plt_add2 (api->plt_get_count (), title);
    ddb_playlist_t *plt = idx >= 0 ? api->plt_get_for_idx (idx) : NULL;
    if (plt == NULL) {
        return;
    }
    gtkui_playlist_replace_with_loaded (api, plt, loaded, fname, success, NULL);
    api->plt_set_curr (plt);
    api->plt_save_config (plt);
    api->plt_unref (plt);
}

int
gtkui_playlist_save_to_file (DB_functions_t *api, ddb_playlist_t *plt, const char *fname) {
    if (api->plt_save (plt, NULL, NULL, fname, NULL, NULL, NULL) < 0) {
        return -1;
    }
    api->plt_set_file_path (plt, fname);
    return 0;
}
