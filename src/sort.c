/*
    DeaDBeeF -- the music player
    Copyright (C) 2009-2015 Oleksiy Yakovenko and other contributors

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

#include <sys/time.h>
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
#include "utf8.h"
#include "sort.h"
#include "tf.h"
#include "pltmeta.h"
#include "plmeta.h"
#include "messagepump.h"
#include "undo/undobuffer.h"
#include "undo/undomanager.h"
#include "undo/undo_playlist.h"

//#define trace(...) { fprintf(stderr, __VA_ARGS__); }
#define trace(fmt,...)

static void
plt_sort_internal (playlist_t *playlist, int iter, int id, ddb_tf_context_t *tf_context, const char *tf_bytecode, const char *format, int order, int version, int is_autosorting);

static void
plt_sort_v2_internal (playlist_t *plt, int iter, int id, ddb_tf_context_t *tf_context, const char *tf_bytecode, const char *format, int order, int is_autosorting) {
    ddb_undobuffer_t *undobuffer = ddb_undomanager_get_buffer (ddb_undomanager_shared ());
    if (plt->undo_enabled) {
        pl_lock ();
        int count = plt->count[PL_MAIN];
        if (count != 0) {
            playItem_t **tracks = calloc (count, sizeof (playItem_t *));
            int index = 0;
            for (playItem_t *it = plt->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
                tracks[index++] = it;
            }
            undo_remove_items(undobuffer, plt, tracks, count);
            free (tracks);
        }
    }

    plt_sort_internal (plt, iter, id, tf_context, tf_bytecode, format, order, 1, is_autosorting);

    if (plt->undo_enabled) {
        int count = plt->count[PL_MAIN];
        if (count != 0) {
            playItem_t **tracks = calloc (count, sizeof (playItem_t *));
            int index = 0;
            for (playItem_t *it = plt->head[PL_MAIN]; it != NULL; it = it->next[PL_MAIN]) {
                tracks[index++] = it;
            }
            undo_insert_items(undobuffer, plt, tracks, count);
            free (tracks);
        }
        pl_unlock ();
    }
}

void
plt_sort_v2 (playlist_t *plt, int iter, int id, const char *format, int order) {
    plt_sort_v2_internal(plt, iter, id, NULL, NULL, format, order, 0);
}

void
plt_sort_v3 (ddb_tf_context_t *tf_ctx, const char *tf_bytecode, int iter, int id, int order) {
    playlist_t *plt = NULL;
    if (tf_ctx != NULL) {
        plt = (playlist_t *)tf_ctx->plt;
    }
    plt_sort_v2_internal(plt, iter, id, tf_ctx, tf_bytecode, NULL, order, 0);
}

// sort for title formatting v1
void
plt_sort (playlist_t *playlist, int iter, int id, const char *format, int order) {
    ddb_tf_context_t ctx;
    ddb_tf_context_t *ctxptr = NULL;
    char *tf_bytecode = NULL;
    if (format != NULL) {
        tf_bytecode = tf_compile (format);
        ctx._size = sizeof (ctx);
        ctx.it = NULL;
        ctx.plt = (ddb_playlist_t *)playlist;
        ctx.idx = -1;
        ctx.id = id;
        ctxptr = &ctx;
    }

    plt_sort_internal (playlist, iter, id, ctxptr, tf_bytecode, NULL, order, 0, 0);
}

static int pl_sort_is_duration;
static int pl_sort_is_track;
static int pl_sort_ascending;
static int pl_sort_id;
static int pl_sort_version; // 0: use pl_sort_format, 1: use pl_sort_tf_bytecode
static const char *pl_sort_format;
static const char *pl_sort_tf_bytecode;
static ddb_tf_context_t pl_sort_tf_ctx;

static int
strcasecmp_numeric (const char *a, const char *b) {
    if (isdigit (*a) && isdigit (*b)) {
        int anum = *a-'0';
        const char *ae = a+1;
        while (*ae && isdigit (*ae)) {
            anum *= 10;
            anum += *ae-'0';
            ae++;
        }
        int bnum = *b-'0';
        const char *be = b+1;
        while (*be && isdigit (*be)) {
            bnum *= 10;
            bnum += *be-'0';
            be++;
        }
        if (anum == bnum) {
            return u8_strcasecmp (ae, be);
        }
        return anum - bnum;
    }
    return u8_strcasecmp (a,b);
}

// Some formats store the total in the same field (1/12), it's not a part of the track number.
static int
is_track_number_end (char c) {
    return c == 0 || c == '/';
}

// Tracks without a number come first, then the ones starting with a digit (1, 1a, 1b, 2), then the rest (A1, A2, A10).
static int
compare_track_numbers (const char *a, const char *b) {
    int group_a = a == NULL ? 0 : (isdigit ((unsigned char)*a) ? 1 : 2);
    int group_b = b == NULL ? 0 : (isdigit ((unsigned char)*b) ? 1 : 2);
    if (group_a != group_b) {
        return group_a - group_b;
    }
    if (a == NULL) {
        return 0;
    }

    while (!is_track_number_end (*a) && !is_track_number_end (*b)) {
        if (isdigit ((unsigned char)*a) && isdigit ((unsigned char)*b)) {
            char *end_a;
            char *end_b;
            long num_a = strtol (a, &end_a, 10);
            long num_b = strtol (b, &end_b, 10);
            if (num_a != num_b) {
                return num_a < num_b ? -1 : 1;
            }
            a = end_a;
            b = end_b;
        }
        else {
            int res = tolower ((unsigned char)*a) - tolower ((unsigned char)*b);
            if (res != 0) {
                return res;
            }
            a++;
            b++;
        }
    }
    return is_track_number_end (*b) - is_track_number_end (*a);
}

static int
pl_sort_compare_str (playItem_t *a, playItem_t *b) {
    if (pl_sort_is_duration) {
        int64_t dur_a = (int64_t)((double)a->_duration * 100000);
        int64_t dur_b = (int64_t)((double)b->_duration * 100000);
        return !pl_sort_ascending ? (int)(dur_b - dur_a) : (int)(dur_a - dur_b);
    }
    else if (pl_sort_is_track) {
        int res = compare_track_numbers (pl_find_meta_raw (a, "track"), pl_find_meta_raw (b, "track"));
        return !pl_sort_ascending ? -res : res;
    }
    else {
        char tmp1[1024];
        char tmp2[1024];
        if (pl_sort_version == 0) {
            pl_format_title (a, -1, tmp1, sizeof (tmp1), pl_sort_id, pl_sort_format);
            pl_format_title (b, -1, tmp2, sizeof (tmp2), pl_sort_id, pl_sort_format);
        }
        else {
            pl_sort_tf_ctx.id = pl_sort_id;
            pl_sort_tf_ctx.it = (ddb_playItem_t *)a;
            tf_eval(&pl_sort_tf_ctx, pl_sort_tf_bytecode, tmp1, sizeof(tmp1));
            pl_sort_tf_ctx.it = (ddb_playItem_t *)b;
            tf_eval(&pl_sort_tf_ctx, pl_sort_tf_bytecode, tmp2, sizeof(tmp2));
        }
        int res = strcasecmp_numeric (tmp1, tmp2);
        if (!pl_sort_ascending) {
            res = -res;
        }
        return res;
    }
}

static int
qsort_cmp_func (const void *a, const void *b) {
    playItem_t *aa = *((playItem_t **)a);
    playItem_t *bb = *((playItem_t **)b);
    return pl_sort_compare_str (aa, bb);
}

// Sort incoming items in their existing slots, keeping all older items in place.
static void
plt_sort_array (playItem_t **array, int count, int order, int added_only) {
    playItem_t **items = array;
    int n = count;
    if (added_only) {
        items = malloc (count * sizeof (*items));
        if (items == NULL) {
            return;
        }
        n = 0;
        for (int i = 0; i < count; i++) {
            if (array[i]->added) {
                items[n++] = array[i];
            }
        }
    }

    if (order == DDB_SORT_RANDOM) {
        for (int i = 0; i < n - 1; i++) {
            int j = (int)(i + (rand () / (float)RAND_MAX * (n - i)));
            playItem_t *tmp = items[i];
            items[i] = items[j];
            items[j] = tmp;
        }
    }
    else {
#if HAVE_MERGESORT
        mergesort (items, n, sizeof (*items), qsort_cmp_func);
#else
        qsort (items, n, sizeof (*items), qsort_cmp_func);
#endif
    }

    if (added_only) {
        int j = 0;
        for (int i = 0; i < count; i++) {
            if (array[i]->added) {
                array[i] = items[j++];
            }
        }
        free (items);
    }
}

static void
plt_sort_random (playlist_t *playlist, int iter, int added_only) {
    if (!playlist->head[iter] || !playlist->head[iter]->next[iter]) {
        return;
    }

    pl_lock ();

    const int playlist_count = playlist->count[iter];
    playItem_t **array = calloc (playlist_count, sizeof (playItem_t *));
    int idx = 0;
    int count = 0;
    for (playItem_t *it = playlist->head[iter]; it; it = it->next[iter], idx++, count++) {
        array[idx] = it;
    }

    plt_sort_array (array, playlist_count, DDB_SORT_RANDOM, added_only);

    playItem_t *prev = NULL;
    playlist->head[iter] = 0;
    for (idx = 0; idx < count; idx++) {
        playItem_t *it = array[idx];
        it->prev[iter] = prev;
        it->next[iter] = NULL;
        if (!prev) {
            playlist->head[iter] = it;
        }
        else {
            prev->next[iter] = it;
        }
        prev = it;
    }
    playlist->tail[iter] = array[playlist->count[iter]-1];

    free (array);

    plt_modified (playlist);

    pl_unlock ();
}

// version 0: title formatting v1
// version 1: title formatting v2
static void
plt_sort_internal (playlist_t *playlist, int iter, int id, ddb_tf_context_t *tf_context, const char *tf_bytecode, const char *format, int order, int version, int is_autosorting) {

    pl_lock ();

    if (playlist->head[iter] == NULL || playlist->head[iter]->next[iter] == NULL) {
        pl_unlock ();
        return;
    }

    // autosort_enabled: 0 is off, 1 sorts the entire playlist, 2 only the tracks which are being added
    int added_only =
        is_autosorting && playlist->files_adding && plt_find_meta_int (playlist, "autosort_enabled", 0) == 2;
    int ascending = order == DDB_SORT_DESCENDING ? 0 : 1;

    if (tf_bytecode == NULL) {
        if (order == DDB_SORT_RANDOM) {
            if (!is_autosorting) {
                plt_replace_meta (playlist, "autosort_mode", "random");
            }
            plt_sort_random (playlist, iter, added_only);
            pl_unlock ();
            return;
        }
        if (!is_autosorting)
        {
            plt_set_meta_int (playlist, "autosort_ascending", ascending);
            if (version != 0 && format != NULL) {
                plt_replace_meta (playlist, "autosort_mode", "tf");
                plt_replace_meta (playlist, "autosort_tf", format);
            }
        }

        if (format == NULL || id == DB_COLUMN_FILENUMBER) {
            pl_unlock ();
            return;
        }
    }

    struct timeval tm1;
    gettimeofday (&tm1, NULL);
    pl_sort_ascending = ascending;
    trace ("ascending: %d\n", ascending);
    pl_sort_id = id;

    char *free_tf_bytecode = NULL;

    pl_sort_version = version;
    if (tf_bytecode == NULL) {
        if (version == 0) {
            pl_sort_format = format;
            pl_sort_tf_bytecode = NULL;
        }
        else {
            pl_sort_format = NULL;
            free_tf_bytecode = tf_compile (format);
            pl_sort_tf_bytecode = free_tf_bytecode;
            pl_sort_tf_ctx._size = sizeof (pl_sort_tf_ctx);
            pl_sort_tf_ctx.it = NULL;
            pl_sort_tf_ctx.plt = (ddb_playlist_t *)playlist;
            pl_sort_tf_ctx.idx = -1;
            pl_sort_tf_ctx.id = id;
        }
    }
    else {
        pl_sort_format = NULL;
        pl_sort_tf_bytecode = tf_bytecode;
        memcpy (&pl_sort_tf_ctx, tf_context, tf_context->_size);
    }

    if (format && id == -1
        && ((version == 0 && !strcmp (format, "%l"))
            || (version == 1 && !strcmp (format, "%length%")))
        ) {
        pl_sort_is_duration = 1;
    }
    else {
        pl_sort_is_duration = 0;
    }
    if (format && id == -1
        && ((version == 0 && !strcmp (format, "%n"))
            || (version == 1 && (!strcmp (format, "%track number%") || !strcmp (format, "%tracknumber%"))))
        ) {
        pl_sort_is_track = 1;
    }
    else {
        pl_sort_is_track = 0;
    }

    int cursor = plt_get_cursor (playlist, PL_MAIN);
    playItem_t *track_under_cursor = NULL;
    if (cursor != -1) {
        track_under_cursor = plt_get_item_for_idx (playlist, cursor, PL_MAIN);
    }
    playItem_t **array = malloc (playlist->count[iter] * sizeof (playItem_t *));
    int idx = 0;
    for (playItem_t *it = playlist->head[iter]; it; it = it->next[iter], idx++) {
        array[idx] = it;
    }

    plt_sort_array (array, playlist->count[iter],
        ascending ? DDB_SORT_ASCENDING : DDB_SORT_DESCENDING, added_only);
    playItem_t *prev = NULL;
    playlist->head[iter] = 0;
    for (idx = 0; idx < playlist->count[iter]; idx++) {
        playItem_t *it = array[idx];
        it->prev[iter] = prev;
        it->next[iter] = NULL;
        if (!prev) {
            playlist->head[iter] = it;
        }
        else {
            prev->next[iter] = it;
        }
        prev = it;
    }

    playlist->tail[iter] = array[playlist->count[iter]-1];

    free (array);

    if (track_under_cursor) {
        cursor = plt_get_item_idx (playlist, track_under_cursor, PL_MAIN);
        plt_set_cursor (playlist, PL_MAIN, cursor);
        pl_item_unref (track_under_cursor);
    }

    plt_modified (playlist);

    if (version == 0) {
        pl_sort_format = NULL;
    }

    if (version == 1) {
        if (free_tf_bytecode != NULL) {
            tf_free (free_tf_bytecode);
            free_tf_bytecode = NULL;
        }
        pl_sort_tf_bytecode = NULL;
        memset (&pl_sort_tf_ctx, 0, sizeof (pl_sort_tf_ctx));
    }

    pl_unlock ();
}

void
sort_track_array (playlist_t *playlist, playItem_t **tracks, int num_tracks, const char *format, int order) {
    if (order != DDB_SORT_DESCENDING && order != DDB_SORT_ASCENDING) {
        // unsupported
        return;
    }
    int ascending = order == DDB_SORT_DESCENDING ? 0 : 1;

    if (format == NULL || !tracks || !num_tracks) {
        return;
    }

    pl_lock ();
    pl_sort_ascending = ascending;
    pl_sort_id = -1;

    pl_sort_version = 1;
    pl_sort_format = NULL;
    char *tf_bytecode = tf_compile (format);
    pl_sort_tf_bytecode = tf_bytecode;
    pl_sort_tf_ctx._size = sizeof (pl_sort_tf_ctx);
    pl_sort_tf_ctx.it = NULL;
    pl_sort_tf_ctx.plt = (ddb_playlist_t *)playlist;
    pl_sort_tf_ctx.idx = -1;
    pl_sort_tf_ctx.id = -1;

    if (format
        && !strcmp (format, "%length%")) {
        pl_sort_is_duration = 1;
    }
    else {
        pl_sort_is_duration = 0;
    }
    if (format
        && (!strcmp (format, "%track number%") || !strcmp (format, "%tracknumber%"))) {
        pl_sort_is_track = 1;
    }
    else {
        pl_sort_is_track = 0;
    }

#if HAVE_MERGESORT
    mergesort (tracks, num_tracks, sizeof (playItem_t *), qsort_cmp_func);
#else
    qsort (tracks, num_tracks, sizeof (playItem_t *), qsort_cmp_func);
#endif

    tf_free (tf_bytecode);
    tf_bytecode = NULL;
    pl_sort_tf_bytecode = NULL;
    memset (&pl_sort_tf_ctx, 0, sizeof (pl_sort_tf_ctx));

    pl_unlock ();
}

void
plt_autosort (playlist_t *plt) {
    pl_lock ();
    int autosort_enabled = plt_find_meta_int (plt, "autosort_enabled", 0);
    if (!autosort_enabled) {
        pl_unlock ();
        return;
    }

    const char *autosort_mode = plt_find_meta (plt, "autosort_mode");
    if (!autosort_mode) {
        pl_unlock ();
        return;
    }

    if (!strcmp (autosort_mode, "tf")) {
        int ascending = plt_find_meta_int (plt, "autosort_ascending", 0);
        const char *fmt = plt_find_meta (plt, "autosort_tf");
        if (!fmt) {
            pl_unlock ();
            return;
        }
        plt_sort_v2_internal (plt, PL_MAIN, -1, NULL, NULL, fmt, ascending ? DDB_SORT_ASCENDING : DDB_SORT_DESCENDING, 1);
    }
    else if (!strcmp (autosort_mode, "random")) {
        plt_sort_v2_internal (plt, PL_MAIN, -1, NULL, NULL, NULL, DDB_SORT_RANDOM, 1);
    }

    plt_save_config (plt);

    messagepump_push (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
    pl_unlock ();
}
