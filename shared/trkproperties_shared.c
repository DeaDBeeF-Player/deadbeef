/*
 DeaDBeeF -- the music player
 Copyright (C) 2009-2016 Oleksiy Yakovenko and other contributors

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

#include <assert.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include "trkproperties_shared.h"
#include <deadbeef/deadbeef.h>
#include "../src/utf8.h"

extern DB_functions_t *deadbeef;

// full metadata
const char *trkproperties_types[] = {
    "artist", "Artist Name",
    "title", "Track Title",
    "album", "Album Title",
    "year", "Date",
    "genre", "Genre",
    "composer", "Composer",
    "album artist", "Album Artist",
    "track", "Track Number",
    "numtracks", "Total Tracks",
    "disc", "Disc Number",
    "numdiscs", "Total Discs",
    "comment", "Comment",
    "discid", "Disc ID",
    "encoder", "Encoder",
    "lyrics", "Lyrics",
    "band", "Band",
    NULL
};

const char *trkproperties_hc_props[] = {
    ":URI", "Location",
    ":TRACKNUM", "Subtrack Index",
    ":DURATION", "Duration",
    ":TAGS", "Tag Type(s)",
    ":HAS_EMBEDDED_CUESHEET", "Embedded Cuesheet",
    ":DECODER", "Codec",
    ":FILETYPE", "File Type",
    ":CODEC_PROFILE", "Codec Profile",
    ":STARTSAMPLE", "Start Sample",
    ":ENDSAMPLE", "End Sample",
    ":FILE_SIZE", "File Size",
    ":BPS", "Bits Per Sample",
    ":CHANNELS", "Channels",
    ":SAMPLERATE", "Sample Rate",
    ":BITRATE", "Bitrate",
    ":MEDIALIB_SCAN_TIME", "Medialib Scan Time",
    NULL
};

int
trkproperties_build_key_list (const char ***pkeys, int props, DB_playItem_t **tracks, int numtracks) {
    int sz = 20;
    const char **keys = malloc (sizeof (const char *) * sz);
    if (!keys) {
        fprintf (stderr, "fatal: out of memory allocating key list\n");
        assert (0);
        return 0;
    }

    int n = 0;

    for (int i = 0; i < numtracks; i++) {
        DB_metaInfo_t *meta = deadbeef->pl_get_metadata_head (tracks[i]);
        while (meta) {
            if (meta->key[0] != '!' && ((props && meta->key[0] == ':') || (!props && meta->key[0] != ':'))) {
                int k = 0;
                for (; k < n; k++) {
                    if (meta->key == keys[k]) {
                        break;
                    }
                }
                if (k == n) {
                    if (n >= sz) {
                        sz *= 2;
                        keys = realloc (keys, sizeof (const char *) * sz);
                        if (!keys) {
                            fprintf (stderr, "fatal: out of memory reallocating key list (%d keys)\n", sz);
                            assert (0);
                        }
                    }
                    keys[n++] = meta->key;
                }
            }
            meta = meta->next;
        }
    }

    *pkeys = keys;
    return n;
}

void
trkproperties_free_track_list (DB_playItem_t ***_tracks, int *_numtracks) {
    DB_playItem_t **tracks = *_tracks;
    int numtracks = *_numtracks;

    if (tracks) {
        for (int i = 0; i < numtracks; i++) {
            deadbeef->pl_item_unref (tracks[i]);
        }
        free (tracks);
    }

    *_tracks = NULL;
    *_numtracks = 0;
}

void
trkproperties_build_track_list_for_ctx (ddb_playlist_t *plt, int ctx, DB_playItem_t ***_tracks, int *_numtracks) {
    DB_playItem_t *playing_track = NULL;
    if (ctx == DDB_ACTION_CTX_NOWPLAYING) {
        playing_track = deadbeef->streamer_get_playing_track_safe ();
    }

    deadbeef->pl_lock ();

    int num = 0;
    if (ctx == DDB_ACTION_CTX_SELECTION) {
        num = deadbeef->plt_getselcount (plt);
    }
    else if (ctx == DDB_ACTION_CTX_PLAYLIST) {
        num = deadbeef->plt_get_item_count (plt, PL_MAIN);
    }
    else if (ctx == DDB_ACTION_CTX_NOWPLAYING) {
        num = 1;
    }
    if (num <= 0) {
        deadbeef->pl_unlock ();
        if (playing_track) {
            deadbeef->pl_item_unref (playing_track);
        }
        return;
    }

    DB_playItem_t **tracks = calloc (num, sizeof (DB_playItem_t *));
    if (!tracks) {
        fprintf (stderr, "trkproperties: failed to alloc %d bytes to store selected tracks\n", (int)(num * sizeof (void *)));
        deadbeef->pl_unlock ();
        if (playing_track) {
            deadbeef->pl_item_unref (playing_track);
        }
        return;
    }

    if (ctx == DDB_ACTION_CTX_NOWPLAYING) {
        if (!playing_track) {
            free (tracks);
            tracks = NULL;
            deadbeef->pl_unlock ();
            return;
        }
        deadbeef->pl_item_ref (playing_track);
        tracks[0] = playing_track;
    }
    else {
        int n = 0;
        DB_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
        while (it) {
            if (ctx == DDB_ACTION_CTX_PLAYLIST || deadbeef->pl_is_selected (it)) {
                assert (n < num);
                deadbeef->pl_item_ref (it);
                tracks[n++] = it;
            }
            DB_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
            deadbeef->pl_item_unref (it);
            it = next;
        }
    }
    *_numtracks = num;
    *_tracks = tracks;

    deadbeef->pl_unlock ();

    if (playing_track) {
        deadbeef->pl_item_unref (playing_track);
    }
}

DB_decoder_t *
trkproperties_decoder_of_track (DB_playItem_t *track) {
    DB_decoder_t *decoder = NULL;
    deadbeef->pl_lock ();
    const char *id = deadbeef->pl_find_meta_raw (track, ":DECODER");
    if (id) {
        DB_decoder_t **decoders = deadbeef->plug_get_decoder_list ();
        for (int i = 0; decoders[i]; i++) {
            if (!strcmp (decoders[i]->plugin.id, id)) {
                decoder = decoders[i];
                break;
            }
        }
    }
    deadbeef->pl_unlock ();
    return decoder;
}

static int
_is_local (DB_playItem_t *track) {
    deadbeef->pl_lock ();
    const char *uri = deadbeef->pl_find_meta_raw (track, ":URI");
    int res = uri && deadbeef->is_local_file (uri);
    deadbeef->pl_unlock ();
    return res;
}

// Replaces the tags of the track with those in its file. The track stays as it is if they can't be read.
static void
_read_tags_of_file (DB_playItem_t *track, DB_decoder_t *decoder) {
    // Some plugins remove the tags of the track before they fail, so they get another copy
    DB_playItem_t *file_track = deadbeef->pl_item_alloc ();
    deadbeef->pl_item_copy (file_track, track);
    deadbeef->pl_set_item_flags (file_track, deadbeef->pl_get_item_flags (file_track) & ~DDB_TAG_MASK);
    if (decoder->read_metadata (file_track) == 0) {
        trkproperties_copy_written_track (track, file_track);
    }
    deadbeef->pl_item_unref (file_track);
}

static int
_is_same_value (DB_metaInfo_t *a, DB_metaInfo_t *b) {
    return a && b && a->valuesize == b->valuesize && !memcmp (a->value, b->value, a->valuesize);
}

void
trkproperties_add_tags_of_file (DB_playItem_t *edited, DB_playItem_t *original) {
    if ((deadbeef->pl_get_item_flags (original) & (DDB_IS_SUBTRACK | DDB_TAG_CUESHEET)) != DDB_IS_SUBTRACK || !_is_local (original)) {
        return;
    }
    DB_decoder_t *decoder = trkproperties_decoder_of_track (original);
    if (!decoder || !decoder->read_metadata) {
        return;
    }

    DB_playItem_t *file_track = deadbeef->pl_item_alloc ();
    deadbeef->pl_item_copy (file_track, original);
    deadbeef->pl_set_item_flags (file_track, deadbeef->pl_get_item_flags (file_track) & ~DDB_TAG_MASK);
    if (decoder->read_metadata (file_track) == 0) {
        deadbeef->pl_lock ();
        // the fields which were removed
        for (DB_metaInfo_t *meta = deadbeef->pl_get_metadata_head (original); meta; meta = meta->next) {
            if (meta->key[0] != ':' && meta->key[0] != '!' && !deadbeef->pl_meta_for_key (edited, meta->key)) {
                deadbeef->pl_delete_meta (file_track, meta->key);
            }
        }
        // the fields which were changed
        for (DB_metaInfo_t *meta = deadbeef->pl_get_metadata_head (edited); meta; meta = meta->next) {
            if (meta->key[0] != ':' && meta->key[0] != '!'
                && !_is_same_value (meta, deadbeef->pl_meta_for_key (original, meta->key))) {
                deadbeef->pl_delete_meta (file_track, meta->key);
                deadbeef->pl_append_meta_full (file_track, meta->key, meta->value, meta->valuesize);
            }
        }
        deadbeef->pl_unlock ();
        trkproperties_copy_written_track (edited, file_track);
    }
    deadbeef->pl_item_unref (file_track);
}

static int
_compare_tracks (const void *a, const void *b) {
    const DB_playItem_t *p = *(DB_playItem_t *const *)a;
    const DB_playItem_t *q = *(DB_playItem_t *const *)b;
    return (p > q) - (p < q);
}

// Calls the function for each playlist which has at least one of the tracks
static void
_for_playlists_of_tracks (DB_playItem_t **tracks, int numtracks, void (*func) (ddb_playlist_t *plt)) {
    if (numtracks <= 0) {
        return;
    }
    // (pl_get_playlist would search all playlists for each of the tracks)
    DB_playItem_t **sorted = malloc (numtracks * sizeof (DB_playItem_t *));
    if (!sorted) {
        return;
    }
    memcpy (sorted, tracks, numtracks * sizeof (DB_playItem_t *));
    qsort (sorted, numtracks, sizeof (DB_playItem_t *), _compare_tracks);

    deadbeef->pl_lock ();
    int count = deadbeef->plt_get_count ();
    for (int i = 0; i < count; i++) {
        ddb_playlist_t *plt = deadbeef->plt_get_for_idx (i);
        int found = 0;
        DB_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
        while (it) {
            found = bsearch (&it, sorted, numtracks, sizeof (DB_playItem_t *), _compare_tracks) != NULL;
            DB_playItem_t *next = found ? NULL : deadbeef->pl_get_next (it, PL_MAIN);
            deadbeef->pl_item_unref (it);
            it = next;
        }
        if (found) {
            func (plt);
        }
        deadbeef->plt_unref (plt);
    }
    deadbeef->pl_unlock ();
    free (sorted);
}

// Only sorting of the entire playlist (1): no tracks were added. A random order doesn't depend on the tags.
static void
_autosort_after_reload (ddb_playlist_t *plt) {
    if (deadbeef->plt_find_meta_int (plt, "autosort_enabled", 0) != 1) {
        return;
    }
    const char *mode = deadbeef->plt_find_meta (plt, "autosort_mode");
    if (mode && strcmp (mode, "random")) {
        deadbeef->plt_autosort (plt);
    }
}

void
trkproperties_reload_tags (DB_playItem_t **tracks, int numtracks) {
    for (int i = 0; i < numtracks; i++) {
        if (!_is_local (tracks[i]) || (deadbeef->pl_get_item_flags (tracks[i]) & DDB_IS_SUBTRACK)) {
            continue;
        }
        DB_decoder_t *decoder = trkproperties_decoder_of_track (tracks[i]);
        if (decoder && decoder->read_metadata) {
            _read_tags_of_file (tracks[i], decoder);
        }
    }
    _for_playlists_of_tracks (tracks, numtracks, _autosort_after_reload);
}

int
trkproperties_write_track (DB_playItem_t *track) {
    DB_decoder_t *decoder = trkproperties_decoder_of_track (track);
    if (!decoder || !decoder->write_metadata) {
        return 0;
    }
    int is_cue_track = (deadbeef->pl_get_item_flags (track) & DDB_TAG_CUESHEET) != 0;
    int err = decoder->write_metadata (track);
    if (!_is_local (track)) {
        return 0; // the tags of a stream are only in the playlist
    }
    if (err) {
        return -1;
    }
    if (is_cue_track || !decoder->read_metadata) {
        return 0;
    }

    _read_tags_of_file (track, decoder);
    return 0;
}

static void
_mark_playlist_modified (ddb_playlist_t *plt) {
    deadbeef->plt_modified (plt);
}

void
trkproperties_mark_playlists_modified (DB_playItem_t **tracks, int numtracks) {
    _for_playlists_of_tracks (tracks, numtracks, _mark_playlist_modified);
}

void
trkproperties_copy_written_track (DB_playItem_t *to, DB_playItem_t *from) {
    static const char *replaygain_keys[] = {
        ":REPLAYGAIN_ALBUMGAIN",
        ":REPLAYGAIN_ALBUMPEAK",
        ":REPLAYGAIN_TRACKGAIN",
        ":REPLAYGAIN_TRACKPEAK",
        NULL,
    };

    deadbeef->pl_lock ();
    DB_metaInfo_t *meta = deadbeef->pl_get_metadata_head (to);
    while (meta) {
        DB_metaInfo_t *next = meta->next;
        if (meta->key[0] != ':' && meta->key[0] != '!') {
            deadbeef->pl_delete_metadata (to, meta);
        }
        meta = next;
    }
    // These internal fields come from the tags
    for (int i = 0; replaygain_keys[i]; i++) {
        if (!deadbeef->pl_meta_for_key (from, replaygain_keys[i])) {
            deadbeef->pl_delete_meta (to, replaygain_keys[i]);
        }
    }
    // pl_item_copy leaves fields alone which are still there
    for (meta = deadbeef->pl_get_metadata_head (from); meta; meta = meta->next) {
        if (meta->key[0] == ':') {
            deadbeef->pl_replace_meta (to, meta->key, meta->value);
        }
    }
    deadbeef->pl_item_copy (to, from);
    deadbeef->pl_unlock ();
}

static int
string_append_multivalue (char *out, int size, DB_metaInfo_t *meta, int *clipped) {
    int initsize = size;
    const char *p = meta->value;
    const char *end = p + meta->valuesize;
    while (p < end) {
        int l = (int)strlen (p) + 1;
        if (l > size) {
            l = size-1;
            *clipped = 1;
            u8_strnbcpy (out, p, (int)l);
            out[l] = 0;
            out += l;
            size -= l;
            break;
        }

        memcpy (out, p, (int)l);

        p += l;
        out += l-1;
        size -= l-1;

        if (p != end) {
            if (size < 3) {
                *clipped = 1;
                break;
            }
            memcpy (out, "; ", 3);
            out += 2;
            size -= 2;
        }
    }
    return initsize - size;
}

int
trkproperties_get_field_value (char *out, int size, const char *key, DB_playItem_t **tracks, int numtracks) {
    int multiple = 0;
    char *out_start = out;
    int clipped = 0;
    *out = 0;
    if (numtracks == 0) {
        return 0;
    }
    deadbeef->pl_lock ();
    const char **prev = malloc (sizeof (const char *) * numtracks);
    memset (prev, 0, sizeof (const char *) * numtracks);
    for (int i = 0; i < numtracks; i++) {
        DB_metaInfo_t *meta = deadbeef->pl_meta_for_key (tracks[i], key);
        if (meta && meta->valuesize == 1) {
            meta = NULL;
        }

        if (i > 0) {
            int n = 0;
            for (; n < i; n++) {
                if (prev[n] == (meta ? meta->value : NULL)) {
                    break;
                }
            }
            if (n == i) {
                multiple = 1;
                if (meta) {
                    if (out != out_start) {
                        if (size < 3) {
                            clipped = 1;
                            break;
                        }
                        memcpy (out, "; ", 3);
                        out += 2;
                        size -= 2;
                    }
                    int len = string_append_multivalue (out, size, meta, &clipped);
                    out += len;
                    size -= len;
                }
            }
        }
        else if (meta) {
            int n = string_append_multivalue (out, size, meta, &clipped);
            out += n;
            size -= n;
        }
        prev[i] = meta ? meta->value : NULL;
        if (size < 3) {
            break;
        }
    }
    deadbeef->pl_unlock ();
    if (clipped) {
        // FIXME: This is a hack for strings which don't fit in the preallocated 5K buffer
        // When the code is converted to use dynamic buffer - this can be removed
        int idx = (int)(out - 4 - out_start);
        u8_dec (out_start, &idx);
        char *p = out_start + idx;
        strcpy (p, "...");
    }
    free (prev);
    return multiple;
}

static int
_compare_uris (const void *a, const void *b) {
    return strcmp (*(const char *const *)a, *(const char *const *)b);
}

static int
_is_cue_subtrack (DB_playItem_t *it) {
    const uint32_t mask = DDB_TAG_CUESHEET | DDB_IS_SUBTRACK;
    return (deadbeef->pl_get_item_flags (it) & mask) == mask;
}

// The index of the uri in the sorted array, or -1
static ptrdiff_t
_find_uri (const char *uri, const char **uris, size_t count) {
    const char **found = uri != NULL ? bsearch (&uri, uris, count, sizeof (const char *), _compare_uris) : NULL;
    return found != NULL ? found - uris : -1;
}

// Looks at the tracks after (or before) the given one in its playlist, and marks the files (sorted, each one once)
// which have a track of a CUE sheet that isn't the first one of the file.
static void
_mark_uris_of_cue_subtracks (DB_playItem_t *start, int forward, const char **uris, char *marks, size_t count) {
    DB_playItem_t *it = start;
    deadbeef->pl_item_ref (it);
    while (it != NULL) {
        if (_is_cue_subtrack (it)) {
            ptrdiff_t index = _find_uri (deadbeef->pl_find_meta_raw (it, ":URI"), uris, count);
            if (index >= 0) {
                marks[index] = 1;
            }
        }
        DB_playItem_t *next = forward ? deadbeef->pl_get_next (it, PL_MAIN) : deadbeef->pl_get_prev (it, PL_MAIN);
        deadbeef->pl_item_unref (it);
        it = next;
    }
}

int
trkproperties_find_shared_cue_tracks (DB_playItem_t **tracks, int numtracks, char *shared) {
    if (tracks == NULL || numtracks <= 0) {
        return 0;
    }

    int num_shared = 0;
    const char **uris = malloc (sizeof (const char *) * numtracks);
    char *marks = calloc (numtracks, 1);
    if (uris == NULL || marks == NULL) {
        // It isn't known which files can be written, so write none
        free (uris);
        free (marks);
        memset (shared, 1, numtracks);
        return numtracks;
    }

    deadbeef->pl_lock ();

    // The first track of each file in a CUE sheet is not marked as a subtrack, so look for others with the same file
    size_t count = 0;
    DB_playItem_t *first = NULL;
    for (int i = 0; i < numtracks; i++) {
        shared[i] = _is_cue_subtrack (tracks[i]);
        if (shared[i] || !(deadbeef->pl_get_item_flags (tracks[i]) & DDB_TAG_CUESHEET)) {
            continue;
        }
        const char *uri = deadbeef->pl_find_meta_raw (tracks[i], ":URI");
        if (uri != NULL) {
            uris[count++] = uri;
            if (first == NULL) {
                first = tracks[i];
            }
        }
    }

    if (count > 0) {
        qsort (uris, count, sizeof (const char *), _compare_uris);
        size_t unique = 1;
        for (size_t i = 1; i < count; i++) {
            if (strcmp (uris[i], uris[unique - 1])) {
                uris[unique++] = uris[i];
            }
        }
        count = unique;
        _mark_uris_of_cue_subtracks (first, 1, uris, marks, count);
        _mark_uris_of_cue_subtracks (first, 0, uris, marks, count);
    }

    for (int i = 0; i < numtracks; i++) {
        if (!shared[i] && (deadbeef->pl_get_item_flags (tracks[i]) & DDB_TAG_CUESHEET)) {
            ptrdiff_t index = _find_uri (deadbeef->pl_find_meta_raw (tracks[i], ":URI"), uris, count);
            shared[i] = index >= 0 && marks[index];
        }
        num_shared += shared[i];
    }

    deadbeef->pl_unlock ();

    free (marks);
    free (uris);
    return num_shared;
}

void
trkproperties_log_shared_cue_files (DB_playItem_t **tracks, int numtracks, const char *shared) {
    if (tracks == NULL || numtracks <= 0) {
        return;
    }
    const char **uris = malloc (sizeof (const char *) * numtracks);
    if (uris == NULL) {
        return;
    }

    deadbeef->pl_lock ();
    size_t count = 0;
    for (int i = 0; i < numtracks; i++) {
        const char *uri = shared[i] ? deadbeef->pl_find_meta_raw (tracks[i], ":URI") : NULL;
        if (uri != NULL) {
            uris[count++] = uri;
        }
    }
    qsort (uris, count, sizeof (const char *), _compare_uris);
    for (size_t i = 0; i < count; i++) {
        if (i == 0 || strcmp (uris[i], uris[i - 1])) {
            deadbeef->log ("Tags not written: the file is shared by several tracks of a CUE sheet: %s\n", uris[i]);
        }
    }
    deadbeef->pl_unlock ();

    free (uris);
}

int
trkproperties_field_name_allowed (const char *name) {
    if (strchr (":_!", name[0]) != NULL) { // this includes the empty name
        return 0;
    }

    int only_spaces = 1;
    for (const char *p = name; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (c < 0x20 || c == 0x7f || c == '=') {
            return 0;
        }
        if (c != ' ') {
            only_spaces = 0;
        }
    }
    return !only_spaces;
}
