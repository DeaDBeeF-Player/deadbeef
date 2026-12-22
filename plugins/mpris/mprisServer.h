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

// track, path and default_path are read by the thread that handles player messages and by the D-Bus thread, and
// changed by both: access them only between mprisArtworkLock and mprisArtworkUnlock.
// path and default_path are file:// URIs allocated with GLib (free them with g_free), or NULL.
typedef struct ArtworkData_s {
    ddb_artwork_plugin_t *artwork;
    int64_t source_id;
    DB_playItem_t *track;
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

void* startServer(void*);
void stopServer(void);

void emitVolumeChanged(float);
void emitSeeked(float);
void emitMetadataChanged(int, struct MprisData*);
void emitPlaybackStatusChanged(int, struct MprisData*);
void emitLoopStatusChanged(int);
void emitShuffleStatusChanged(int);
void emitCanGoChanged(struct MprisData *);

void mprisArtworkLock(void);
void mprisArtworkUnlock(void);

// Returns a file:// URI for an absolute local path, with the bytes that are not allowed in a URI (non-ASCII bytes of
// any encoding too) percent-escaped, so that it is valid UTF-8; NULL if the path is NULL or not absolute.
// Free the result with g_free.
char *mprisFileUriFromPath(const char *path);

#endif
