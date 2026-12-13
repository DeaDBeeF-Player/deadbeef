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

    2. Altered source versions must be plainly marked as such, and must not
     misrepresented as being the original software.

    3. This notice may not be removed or altered from any source distribution.
*/

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "relocate.h"

static const char *
_find_scheme_end (const char *s) {
    if (s == NULL || !isalpha ((unsigned char)s[0])) {
        return NULL;
    }
    const char *p = s + 1;
    while (*p != '\0') {
        unsigned char c = (unsigned char)*p;
        if (isalnum (c) || c == '+' || c == '-' || c == '.') {
            p++;
        }
        else {
            break;
        }
    }
    if (p[0] == ':' && p[1] == '/' && p[2] == '/') {
        return p + 3;
    }
    return NULL;
}

static size_t
_normalized_len (const char *path) {
    size_t len = strlen (path);
    const char *scheme_end = _find_scheme_end (path);
    size_t min_len = 1;
    if (scheme_end != NULL) {
        min_len = (size_t)(scheme_end - path);
        if (path[min_len] == '/') {
            min_len += 1;
        }
    }
    while (len > min_len && path[len - 1] == '/') {
        len--;
    }
    return len;
}

char *
ddb_relocate_uri (const char *uri, const char *source_path, const char *dest_path) {
    if (uri == NULL || source_path == NULL || dest_path == NULL) {
        return NULL;
    }
    if (source_path[0] == '\0') {
        return NULL;
    }

    const char *src_scheme_end = _find_scheme_end (source_path);
    const char *path_part = uri;
    size_t scheme_len = 0;
    int has_scheme = 0;

    if (src_scheme_end == NULL) {
        const char *uri_scheme_end = _find_scheme_end (uri);
        if (uri_scheme_end != NULL) {
            scheme_len = (size_t)(uri_scheme_end - uri);
            path_part = uri_scheme_end;
            has_scheme = 1;
        }
    }

    size_t src_len = _normalized_len (source_path);
    size_t dst_len = _normalized_len (dest_path);
    size_t path_len = strlen (path_part);

    if (path_len < src_len || memcmp (path_part, source_path, src_len) != 0) {
        return NULL;
    }

    int src_is_root = (src_len == 1 && source_path[0] == '/');
    const char *remainder = NULL;
    int need_slash = 0;

    if (src_is_root) {
        remainder = path_part + 1;
        if (remainder[0] != '\0' && dst_len > 0 && dest_path[dst_len - 1] != '/') {
            need_slash = 1;
        }
    }
    else {
        char next = path_part[src_len];
        if (next != '\0' && next != '/' && !(has_scheme && next == ':')) {
            return NULL;
        }
        remainder = path_part + src_len;
        if (dst_len == 1 && dest_path[0] == '/' && remainder[0] == '/') {
            remainder++;
        }
    }

    size_t rem_len = strlen (remainder);
    size_t total_len = scheme_len + dst_len + (size_t)need_slash + rem_len;
    char *result = malloc (total_len + 1);
    if (result == NULL) {
        return NULL;
    }

    char *out = result;
    if (scheme_len > 0) {
        memcpy (out, uri, scheme_len);
        out += scheme_len;
    }
    if (dst_len > 0) {
        memcpy (out, dest_path, dst_len);
        out += dst_len;
    }
    if (need_slash) {
        *out++ = '/';
    }
    if (rem_len > 0) {
        memcpy (out, remainder, rem_len);
        out += rem_len;
    }
    *out = '\0';

    if (strcmp (result, uri) == 0) {
        free (result);
        return NULL;
    }

    return result;
}

typedef struct {
    ddb_playItem_t *item;
    char *old_uri;
    char *new_uri;
} _relocate_entry_t;

typedef struct {
    DB_functions_t *deadbeef;
    ddb_undo_interface_t *undo;
    _relocate_entry_t *entries;
    size_t entry_count;
    size_t entry_cap;
    ddb_playlist_t **playlists;
    size_t playlist_count;
    size_t playlist_cap;
} _relocate_undo_ctx_t;

static void
_relocate_undo_deinit (void *raw_ctx) {
    _relocate_undo_ctx_t *ctx = (_relocate_undo_ctx_t *)raw_ctx;
    if (ctx == NULL) {
        return;
    }
    for (size_t i = 0; i < ctx->entry_count; i++) {
        ctx->deadbeef->pl_item_unref (ctx->entries[i].item);
        free (ctx->entries[i].old_uri);
        free (ctx->entries[i].new_uri);
    }
    free (ctx->entries);

    for (size_t i = 0; i < ctx->playlist_count; i++) {
        ctx->deadbeef->plt_unref (ctx->playlists[i]);
    }
    free (ctx->playlists);
    free (ctx);
}

static int
_relocate_ctx_add_entry (_relocate_undo_ctx_t *ctx, ddb_playItem_t *item, const char *old_uri, char *new_uri) {
    if (ctx->entry_count == ctx->entry_cap) {
        size_t new_cap = ctx->entry_cap == 0 ? 16 : ctx->entry_cap * 2;
        _relocate_entry_t *new_entries = realloc (ctx->entries, new_cap * sizeof (_relocate_entry_t));
        if (new_entries == NULL) {
            free (new_uri);
            return -1;
        }
        ctx->entries = new_entries;
        ctx->entry_cap = new_cap;
    }

    char *old_copy = strdup (old_uri);
    if (old_copy == NULL) {
        free (new_uri);
        return -1;
    }

    ctx->deadbeef->pl_item_ref (item);
    ctx->entries[ctx->entry_count].item = item;
    ctx->entries[ctx->entry_count].old_uri = old_copy;
    ctx->entries[ctx->entry_count].new_uri = new_uri;
    ctx->entry_count++;
    return 0;
}

static int
_relocate_ctx_add_playlist (_relocate_undo_ctx_t *ctx, ddb_playlist_t *plt) {
    for (size_t i = 0; i < ctx->playlist_count; i++) {
        if (ctx->playlists[i] == plt) {
            return 0;
        }
    }
    if (ctx->playlist_count == ctx->playlist_cap) {
        size_t new_cap = ctx->playlist_cap == 0 ? 4 : ctx->playlist_cap * 2;
        ddb_playlist_t **new_plts = realloc (ctx->playlists, new_cap * sizeof (ddb_playlist_t *));
        if (new_plts == NULL) {
            return -1;
        }
        ctx->playlists = new_plts;
        ctx->playlist_cap = new_cap;
    }

    ctx->deadbeef->plt_ref (plt);
    ctx->playlists[ctx->playlist_count++] = plt;
    return 0;
}

static void
_relocate_undo_perform (void *raw_ctx) {
    _relocate_undo_ctx_t *ctx = (_relocate_undo_ctx_t *)raw_ctx;
    if (ctx == NULL) {
        return;
    }

    DB_functions_t *deadbeef = ctx->deadbeef;
    ddb_undo_interface_t *undo = ctx->undo;

    _relocate_undo_ctx_t *inv_ctx = NULL;
    if (undo != NULL && undo->append_custom_operation != NULL) {
        inv_ctx = calloc (1, sizeof (_relocate_undo_ctx_t));
        if (inv_ctx != NULL) {
            inv_ctx->deadbeef = deadbeef;
            inv_ctx->undo = undo;
        }
    }

    deadbeef->pl_lock ();
    for (size_t i = 0; i < ctx->entry_count; i++) {
        _relocate_entry_t *e = &ctx->entries[i];
        deadbeef->pl_replace_meta (e->item, ":URI", e->old_uri);
        if (inv_ctx != NULL) {
            char *next_uri = strdup (e->old_uri);
            if (next_uri != NULL) {
                _relocate_ctx_add_entry (inv_ctx, e->item, e->new_uri, next_uri);
            }
        }
    }
    deadbeef->pl_unlock ();

    for (size_t i = 0; i < ctx->playlist_count; i++) {
        ddb_playlist_t *plt = ctx->playlists[i];
        deadbeef->plt_modified (plt);
        if (inv_ctx != NULL) {
            _relocate_ctx_add_playlist (inv_ctx, plt);
        }
    }

    deadbeef->pl_save_all ();

    if (inv_ctx != NULL && inv_ctx->entry_count > 0) {
        undo->append_custom_operation (inv_ctx, _relocate_undo_perform, _relocate_undo_deinit);
        undo->set_action_name ("Relocate");
    }
    else {
        _relocate_undo_deinit (inv_ctx);
    }

    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

static size_t
_relocate_single_playlist (
    DB_functions_t *deadbeef,
    ddb_playlist_t *plt,
    const char *source_path,
    const char *dest_path,
    _relocate_undo_ctx_t *undo_ctx) {
    size_t count = 0;
    ddb_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
    while (it != NULL) {
        const char *uri = deadbeef->pl_find_meta_raw (it, ":URI");
        if (uri != NULL) {
            char *new_uri = ddb_relocate_uri (uri, source_path, dest_path);
            if (new_uri != NULL) {
                if (undo_ctx != NULL) {
                    if (_relocate_ctx_add_entry (undo_ctx, it, uri, new_uri) == 0) {
                        deadbeef->pl_replace_meta (it, ":URI", new_uri);
                        count++;
                    }
                }
                else {
                    deadbeef->pl_replace_meta (it, ":URI", new_uri);
                    free (new_uri);
                    count++;
                }
            }
        }
        ddb_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
    }
    return count;
}

ddb_relocate_result_t
ddb_relocate_playlists (
    DB_functions_t *deadbeef,
    ddb_undo_interface_t *undo,
    const char *source_path,
    const char *dest_path,
    ddb_relocate_scope_t scope) {
    ddb_relocate_result_t result = { 0, 0 };
    if (deadbeef == NULL || source_path == NULL || dest_path == NULL || source_path[0] == '\0') {
        return result;
    }

    _relocate_undo_ctx_t *undo_ctx = calloc (1, sizeof (_relocate_undo_ctx_t));
    if (undo_ctx == NULL) {
        return result;
    }
    undo_ctx->deadbeef = deadbeef;
    undo_ctx->undo = undo;

    deadbeef->pl_lock ();
    if (scope == DDB_RELOCATE_SCOPE_ACTIVE_PLAYLIST) {
        ddb_playlist_t *plt = deadbeef->plt_get_curr ();
        if (plt != NULL) {
            size_t count = _relocate_single_playlist (deadbeef, plt, source_path, dest_path, undo_ctx);
            if (count > 0) {
                result.modified_tracks += count;
                result.modified_playlists += 1;
                _relocate_ctx_add_playlist (undo_ctx, plt);
            }
            deadbeef->plt_unref (plt);
        }
    }
    else {
        int plt_count = deadbeef->plt_get_count ();
        for (int i = 0; i < plt_count; i++) {
            ddb_playlist_t *plt = deadbeef->plt_get_for_idx (i);
            if (plt != NULL) {
                size_t count = _relocate_single_playlist (deadbeef, plt, source_path, dest_path, undo_ctx);
                if (count > 0) {
                    result.modified_tracks += count;
                    result.modified_playlists += 1;
                    _relocate_ctx_add_playlist (undo_ctx, plt);
                }
                deadbeef->plt_unref (plt);
            }
        }
    }
    deadbeef->pl_unlock ();

    if (result.modified_tracks == 0) {
        _relocate_undo_deinit (undo_ctx);
        return result;
    }

    for (size_t i = 0; i < undo_ctx->playlist_count; i++) {
        deadbeef->plt_modified (undo_ctx->playlists[i]);
    }
    deadbeef->pl_save_all ();

    if (undo != NULL && undo->append_custom_operation != NULL) {
        undo->append_custom_operation (undo_ctx, _relocate_undo_perform, _relocate_undo_deinit);
        undo->set_action_name ("Relocate");
        deadbeef->undo_process ();
    }
    else {
        _relocate_undo_deinit (undo_ctx);
    }

    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);

    return result;
}
