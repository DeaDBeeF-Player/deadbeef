/*
    MPRIS plugin for DeaDBeeF Player
    Copyright (C) Peter Lamby and other contributors
    See the file COPYING for more details
*/

#ifndef MPRISSERVER_H_
#define MPRISSERVER_H_

#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>

#define DDB_WARN_DEPRECATED 1
#include <deadbeef/deadbeef.h>
#include "../artwork/artwork.h"

#define SETTING_PREVIOUS_ACTION "mpris2.previous_action"
#define PREVIOUS_ACTION_PREVIOUS 0
#define PREVIOUS_ACTION_PREV_OR_RESTART 1

// track, loading, path and default_path are used by the thread that handles player messages, by the D-Bus thread and by
// the threads of the artwork plugin: access them only between mprisArtworkLock and mprisArtworkUnlock.
// track is the track that path belongs to (with a reference), or NULL; loading is set until its cover query is answered.
// path and default_path are file:// URIs allocated with GLib (free them with g_free), or NULL.
// disconnected (same lock) is set before the artwork plugin stops: no cover may be queried after that.
// Covers are queried with the lock held, and the artwork plugin takes the playlist lock: don't take the artwork lock
// while the playlist lock is held.
typedef struct ArtworkData_s {
    ddb_artwork_plugin_t *artwork;
    int disconnected;
    int64_t source_id;
    DB_playItem_t *track;
    int loading;
    char *path;
    char *default_path;
} ArtworkData_t;

struct MprisData {
    DB_functions_t *deadbeef;
    ArtworkData_t artworkData;
    DB_plugin_action_t *prevOrRestart;
    GDBusNodeInfo *gdbusNodeInfo;
    int previousAction;
};

// prepareServer: before the thread that runs startServer is created.
// stopServer: tells that thread to end, also if it has not entered its main loop yet.
// freeServer: after the thread has been joined.
void prepareServer(void);
void* startServer(void*);
void stopServer(void);
void freeServer(void);

void emitVolumeChanged(float);
void emitSeeked(float);
void emitMetadataChanged(int, struct MprisData*);
void emitPlaybackStatusChanged(int, struct MprisData*);
void emitLoopStatusChanged(int);
void emitShuffleStatusChanged(int);
void emitCanGoChanged(struct MprisData *);

// Soon sends the Metadata and CanGo* properties from the D-Bus thread, each only if it differs from what was sent last.
// Any number of calls before that results in one update.
void scheduleTrackInfoUpdate(struct MprisData *);

void mprisArtworkLock(void);
void mprisArtworkUnlock(void);

// Returns a file:// URI for an absolute local path, with the bytes that are not allowed in a URI (non-ASCII bytes of
// any encoding too) percent-escaped, so that it is valid UTF-8; NULL if the path is NULL or not absolute.
// Free the result with g_free.
char *mprisFileUriFromPath(const char *path);

#endif
