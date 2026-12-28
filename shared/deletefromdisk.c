//
//  deletefromdisk.c
//  ddbcore
//
//  Created by Oleksiy Yakovenko on 24/01/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#include <dirent.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "deletefromdisk.h"

extern DB_functions_t *deadbeef;

// The number of files which are named in the message about files which couldn't be deleted
#define MAX_FAILED_FILE_NAMES 5

#ifdef _WIN32
#    define PATH_SEPARATORS "/\\"
#else
#    define PATH_SEPARATORS "/"
#endif

#pragma mark - Track list

typedef struct {
    ddb_playlist_t *plt;
    ddb_action_context_t ctx;
    DB_playItem_t *it_current_song;
    int idx_current_song;
    DB_playItem_t **tracklist;
    unsigned trackcount;
} ddbUtilTrackListData_t;

typedef struct {
    ddbUtilTrackListData_t *trackList;
    unsigned shouldSkipDeletedTracks;
    unsigned trackListUnowned;
    void *userData;
    ddbDeleteFromDiskControllerDelegate_t delegate;
    unsigned failedFileCount;
    char *failedFileNames[MAX_FAILED_FILE_NAMES]; // the first ones, allocated
} ddbDeleteFromDiskControllerData_t;

ddbUtilTrackList_t
ddbUtilTrackListAlloc (void) {
    return calloc (1, sizeof (ddbUtilTrackListData_t));
}

ddbUtilTrackList_t
ddbUtilTrackListInitWithPlaylist (ddbUtilTrackList_t trackList, ddb_playlist_t *plt, ddb_action_context_t ctx) {
    ddbUtilTrackListData_t *data = trackList;

    data->ctx = ctx;

    deadbeef->plt_ref (plt);
    data->plt = plt;

    data->it_current_song = deadbeef->streamer_get_playing_track_safe ();
    data->idx_current_song = -1;

    if (ctx == DDB_ACTION_CTX_SELECTION) {
        unsigned selcount = deadbeef->plt_getselcount (plt);
        data->tracklist = calloc (selcount, sizeof (DB_playItem_t *));
        DB_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
        while (it) {
            if (data->trackcount == selcount) {
                deadbeef->pl_item_unref (it);
                break;
            }
            DB_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
            const char *uri = deadbeef->pl_find_meta (it, ":URI");
            if (deadbeef->pl_is_selected (it) && deadbeef->is_local_file (uri)) {
                if (it == data->it_current_song) {
                    data->idx_current_song = deadbeef->plt_get_item_idx (plt, it, PL_MAIN);
                }
                deadbeef->pl_item_ref (it);
                data->tracklist[data->trackcount++] = it;
            }
            deadbeef->pl_item_unref (it);
            it = next;
        }
    }
    else if (ctx == DDB_ACTION_CTX_PLAYLIST) {
        unsigned count = deadbeef->plt_get_item_count (plt, PL_MAIN);
        data->tracklist = calloc (count, sizeof (DB_playItem_t *));
        DB_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
        while (it) {
            if (data->trackcount == count) {
                deadbeef->pl_item_unref (it);
                break;
            }
            DB_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
            const char *uri = deadbeef->pl_find_meta (it, ":URI");
            if (deadbeef->is_local_file (uri)) {
                deadbeef->pl_item_ref (it);
                data->tracklist[data->trackcount++] = it;
            }
            deadbeef->pl_item_unref (it);
            it = next;
        }
    }
    else if (ctx == DDB_ACTION_CTX_NOWPLAYING) {
        DB_playItem_t *it = deadbeef->streamer_get_playing_track_safe ();
        if (it) {
            const char *uri = deadbeef->pl_find_meta (it, ":URI");
            if (deadbeef->is_local_file (uri)) {
                data->idx_current_song = deadbeef->plt_get_item_idx (plt, it, PL_MAIN);
                if (data->idx_current_song != -1) {
                    data->tracklist = calloc (1, sizeof (DB_playItem_t *));
                    deadbeef->pl_item_ref (it);
                    data->tracklist[data->trackcount++] = it;
                }
            }
            deadbeef->pl_item_unref (it);
        }
    }
    return trackList;
}

ddbUtilTrackList_t
ddbUtilTrackListInitWithWithTracks (ddbUtilTrackList_t trackList, ddb_playlist_t *plt, ddb_action_context_t ctx, ddb_playItem_t **tracks, unsigned count, ddb_playItem_t *currentTrack, int currentTrackIdx) {
    ddbUtilTrackListData_t *data = trackList;

    data->ctx = ctx;
    if (plt) {
        data->plt = plt;
        deadbeef->plt_ref (plt);
    }

    if (currentTrack) {
        deadbeef->pl_item_ref (currentTrack);
    }
    data->it_current_song = currentTrack;

    data->idx_current_song = currentTrackIdx;

    if (tracks) {
        data->tracklist = calloc (count, sizeof (ddb_playItem_t *));
        for (int i = 0; i < count; i++) {
            ddb_playItem_t *track = tracks[i];
            deadbeef->pl_item_ref (track);
            data->tracklist[i] = track;
        }
    }
    data->trackcount = count;

    return trackList;
}

void ddbUtilTrackListFree (ddbUtilTrackList_t trackList) {
    ddbUtilTrackListData_t *data = trackList;

    if (data->tracklist) {
        for (unsigned i = 0; i < data->trackcount; i++) {
            deadbeef->pl_item_unref (data->tracklist[i]);
        }
        free (data->tracklist);
    }

    if (data->it_current_song) {
        deadbeef->pl_item_unref (data->it_current_song);
    }

    if (data->plt) {
        deadbeef->plt_unref (data->plt);
    }

    free (data);
}

ddb_playItem_t **
ddbUtilTrackListGetTracks (ddbUtilTrackList_t trackList) {
    ddbUtilTrackListData_t *data = trackList;
    return data != NULL ? data->tracklist : NULL;
}

unsigned
ddbUtilTrackListGetTrackCount (ddbUtilTrackList_t trackList) {
    ddbUtilTrackListData_t *data = trackList;
    return data != NULL ? data->trackcount : 0;
}

ddb_playlist_t *ddbUtilTrackListGetPlaylist (ddbUtilTrackList_t trackList) {
    ddbUtilTrackListData_t *data = trackList;
    return data->plt;
}

#pragma mark - Files

static const char *
_file_name (const char *path) {
    const char *name = path;
    for (;;) {
        size_t length = strcspn (name, PATH_SEPARATORS);
        if (name[length] == 0) {
            return name;
        }
        name += length + 1;
    }
}

int
ddbFileIsGone (const char *path) {
    struct stat st;
    if (stat (path, &st) == 0) {
        return 0;
    }

    const char *name = _file_name (path);
    if (name == path || *name == 0) {
        return 0; // not a full path
    }
    char *folder = strdup (path);
    if (!folder) {
        return 0;
    }
    folder[name - path] = 0;
    DIR *dir = opendir (folder);
    free (folder);
    if (!dir) {
        return 0;
    }
    int has_file = 0; // such as a link to a missing file
    int has_others = 0;
    struct dirent *entry;
    while (!has_file && (entry = readdir (dir))) {
        if (!strcmp (entry->d_name, name)) {
            has_file = 1;
        }
        else if (strcmp (entry->d_name, ".") && strcmp (entry->d_name, "..")) {
            has_others = 1;
        }
    }
    closedir (dir);
    return !has_file && has_others;
}

#pragma mark - Controller

ddbDeleteFromDiskController_t ddbDeleteFromDiskControllerAlloc (void) {
    return calloc(1, sizeof (ddbDeleteFromDiskControllerData_t));
}

ddbDeleteFromDiskController_t ddbDeleteFromDiskControllerInitWithPlaylist (ddbDeleteFromDiskController_t ctl, ddb_playlist_t *plt, ddb_action_context_t ctx) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    data->trackList = ddbUtilTrackListInitWithPlaylist(ddbUtilTrackListAlloc(), plt, ctx);
    return ctl;
}

ddbDeleteFromDiskController_t ddbDeleteFromDiskControllerInitWithTrackList (ddbDeleteFromDiskController_t ctl, ddbUtilTrackList_t trackList) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    data->trackList = trackList;
    data->trackListUnowned = 1;
    return ctl;
}

static void
_remove_file_from_all_playlists (const char *search_uri) {
    // The caller is responsible for pl_lock
    int n = deadbeef->plt_get_count ();
    for (int i = 0; i < n; ++i) {
        ddb_playlist_t *plt = deadbeef->plt_get_for_idx (i);
        DB_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
        while (it) {
            DB_playItem_t *next = deadbeef->pl_get_next (it, PL_MAIN);
            const char *uri = deadbeef->pl_find_meta (it, ":URI");
            if (strcmp (uri, search_uri) == 0) {
                deadbeef->plt_remove_item (plt, it);
            }
            deadbeef->pl_item_unref (it);
            it = next;
        }

        deadbeef->plt_unref (plt);
    }
}

static void
_add_failed_file (ddbDeleteFromDiskControllerData_t *data, const char *uri) {
    if (data->failedFileCount < MAX_FAILED_FILE_NAMES) {
        data->failedFileNames[data->failedFileCount] = strdup (_file_name (uri));
    }
    data->failedFileCount++;
}

static void
_delete_and_remove_track_from_all_playlists (ddbDeleteFromDiskController_t ctl, const char *uri, ddb_playlist_t *plt, ddb_playItem_t *it) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    int deleted = data->delegate.deleteFile(ctl, uri);

    if (deleted) {
        _remove_file_from_all_playlists (uri);
    }
    else {
        _add_failed_file (data, uri);
    }
}

typedef struct {
    const char *uri;
    unsigned index;
} _track_uri_t;

static int
_compare_track_uris (const void *a, const void *b) {
    const _track_uri_t *p = a;
    const _track_uri_t *q = b;
    if (p->uri != q->uri) {
        return p->uri > q->uri ? 1 : -1;
    }
    return (p->index > q->index) - (p->index < q->index);
}

// Returns the paths of the files, in the order of the tracks, with NULL for a track whose file is the one of an earlier
// track. Tracks with the same file have the same pointer, because equal metadata values are stored once. The paths belong
// to the tracks, the array is allocated.
static const char **
_copy_uris_of_files (DB_playItem_t **tracks, unsigned count) {
    const char **uris = calloc (count + 1, sizeof (const char *));
    _track_uri_t *sorted = calloc (count + 1, sizeof (_track_uri_t));
    deadbeef->pl_lock ();
    for (unsigned i = 0; i < count; i++) {
        uris[i] = deadbeef->pl_find_meta (tracks[i], ":URI");
        sorted[i].uri = uris[i];
        sorted[i].index = i;
    }
    deadbeef->pl_unlock ();
    qsort (sorted, count, sizeof (_track_uri_t), _compare_track_uris);
    for (unsigned i = 1; i < count; i++) {
        if (sorted[i].uri == sorted[i - 1].uri) {
            uris[sorted[i].index] = NULL;
        }
    }
    free (sorted);
    return uris;
}

void ddbDeleteFromDiskControllerSetShouldSkipDeletedTracks (ddbDeleteFromDiskController_t ctl, int shouldSkipDeletedTracks) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    data->shouldSkipDeletedTracks = shouldSkipDeletedTracks;
}

void ddbDeleteFromDiskControllerSetUserData (ddbDeleteFromDiskController_t ctl, void *userData) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    data->userData = userData;
}

void *ddbDeleteFromDiskControllerGetUserData (ddbDeleteFromDiskController_t ctl) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    return data->userData;
}

// Returns the tracks above the playing one, with a reference to each, or NULL if there are none
static DB_playItem_t **
_copy_tracks_above_current (ddb_playlist_t *plt, DB_playItem_t *current, int *count) {
    *count = 0;
    int idx = deadbeef->plt_get_item_idx (plt, current, PL_MAIN);
    if (idx <= 0) {
        return NULL;
    }
    DB_playItem_t **tracks = calloc (idx, sizeof (DB_playItem_t *));
    DB_playItem_t *it = deadbeef->plt_get_first (plt, PL_MAIN);
    while (it && *count < idx) {
        tracks[(*count)++] = it;
        it = deadbeef->pl_get_next (it, PL_MAIN);
    }
    if (it) {
        deadbeef->pl_item_unref (it);
    }
    return tracks;
}

// Returns the index of the track which now follows the nearest one of the tracks which is still in the playlist.
// Releases the tracks.
static int
_get_index_below_tracks (ddb_playlist_t *plt, DB_playItem_t **tracks, int count) {
    int idx = -1;
    for (int i = count - 1; i >= 0; i--) {
        if (idx == -1) {
            idx = deadbeef->plt_get_item_idx (plt, tracks[i], PL_MAIN);
        }
        deadbeef->pl_item_unref (tracks[i]);
    }
    free (tracks);
    return idx + 1;
}

static void
_warningCallback (ddbDeleteFromDiskController_t ctl, int shouldCancel) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    ddbUtilTrackListData_t *trackListData = data->trackList;

    if (shouldCancel) {
        data->delegate.completed(ctl, shouldCancel);
        return;
    }

    DB_playItem_t **tracklist = trackListData->tracklist;
    unsigned trackcount = trackListData->trackcount;
    ddb_playlist_t *plt = trackListData->plt;

    // Tracks above the playing one may be deleted too, then the next one has another index than the playing one has now
    int should_update_idx = data->shouldSkipDeletedTracks && plt != NULL && trackListData->idx_current_song != -1
        && deadbeef->plt_get_item_idx (plt, trackListData->it_current_song, PL_MAIN) != -1;
    DB_playItem_t **tracks_above = NULL;
    int tracks_above_count = 0;
    if (should_update_idx) {
        tracks_above = _copy_tracks_above_current (plt, trackListData->it_current_song, &tracks_above_count);
    }

    if (tracklist) {
        const char **uris = _copy_uris_of_files (tracklist, trackcount);
        for (unsigned i = 0; i < trackcount; i++) {
            if (uris[i] != NULL) {
                _delete_and_remove_track_from_all_playlists (ctl, uris[i], plt, tracklist[i]);
            }
        }
        free (uris);
    }

    if (should_update_idx) {
        trackListData->idx_current_song = _get_index_below_tracks (plt, tracks_above, tracks_above_count);
    }

    if (data->shouldSkipDeletedTracks
        && ((plt == NULL) || deadbeef->plt_get_item_idx (plt, trackListData->it_current_song, PL_MAIN) == -1)
        && deadbeef->streamer_get_current_playlist () == deadbeef->plt_get_curr_idx ()
        && deadbeef->get_output ()->state () == DDB_PLAYBACK_STATE_PLAYING) {

        if (trackListData->idx_current_song != -1
            && deadbeef->playqueue_get_count () == 0
            && deadbeef->streamer_get_shuffle () == DDB_SHUFFLE_OFF) {
            deadbeef->sendmessage (DB_EV_PLAY_NUM, 0, trackListData->idx_current_song, 0);
        }
        else {
            deadbeef->sendmessage(DB_EV_NEXT, 0, 0, 0);
        }
    }

    // (the tracks were removed from all playlists which had them)
    deadbeef->pl_save_all ();
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);

    data->delegate.completed(ctl, shouldCancel);
}


void ddbDeleteFromDiskControllerRunWithDelegate (ddbDeleteFromDiskController_t ctl, ddbDeleteFromDiskControllerDelegate_t delegate) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    data->delegate = delegate;
    ddbUtilTrackListData_t *trackListData = data->trackList;

    data->delegate.warningMessageForCtx (ctl, trackListData->ctx, trackListData->trackcount, _warningCallback);
}

unsigned
ddbDeleteFromDiskControllerGetFailedFileCount (ddbDeleteFromDiskController_t ctl) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    return data->failedFileCount;
}

unsigned
ddbDeleteFromDiskControllerGetFailedFileNameCount (ddbDeleteFromDiskController_t ctl) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    return data->failedFileCount < MAX_FAILED_FILE_NAMES ? data->failedFileCount : MAX_FAILED_FILE_NAMES;
}

const char *
ddbDeleteFromDiskControllerGetFailedFileName (ddbDeleteFromDiskController_t ctl, unsigned index) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    return data->failedFileNames[index];
}

void ddbDeleteFromDiskControllerFree (ddbDeleteFromDiskController_t ctl) {
    ddbDeleteFromDiskControllerData_t *data = ctl;
    if (data->trackList && !data->trackListUnowned) {
        ddbUtilTrackListFree(data->trackList);
    }
    for (int i = 0; i < MAX_FAILED_FILE_NAMES; i++) {
        free (data->failedFileNames[i]);
    }
    free (data);
}
