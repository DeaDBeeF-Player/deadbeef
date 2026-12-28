//
//  deletefromdisk.h
//  ddbcore
//
//  Created by Oleksiy Yakovenko on 24/01/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#ifndef deletefromdisk_h
#define deletefromdisk_h

#include <deadbeef/deadbeef.h>

#ifdef __cplusplus
extern "C" {
#endif

#pragma mark - UtilTrackList

typedef void *ddbUtilTrackList_t;

ddbUtilTrackList_t ddbUtilTrackListAlloc (void);
ddbUtilTrackList_t ddbUtilTrackListInitWithPlaylist (ddbUtilTrackList_t trackList, ddb_playlist_t *plt, ddb_action_context_t ctx);
ddbUtilTrackList_t ddbUtilTrackListInitWithWithTracks (ddbUtilTrackList_t trackList, ddb_playlist_t *plt, ddb_action_context_t ctx, ddb_playItem_t **tracks, unsigned count, ddb_playItem_t *currentTrack, int currentTrackIdx);
void ddbUtilTrackListFree (ddbUtilTrackList_t trackList);

ddb_playItem_t **ddbUtilTrackListGetTracks (ddbUtilTrackList_t trackList);
unsigned ddbUtilTrackListGetTrackCount (ddbUtilTrackList_t trackList);
ddb_playlist_t *ddbUtilTrackListGetPlaylist (ddbUtilTrackList_t trackList);

#pragma mark - Files

// For a file which couldn't be deleted: returns 1 if it doesn't exist (any more), so its tracks may leave the playlists, or 0 if
// it exists or if that isn't known. When a drive or a server can't be reached, its files seem to be missing too. So a file is
// gone only when its folder is there and has other files: the folder where a drive was mounted can stay, and is empty then.
int ddbFileIsGone (const char *path);

#pragma mark - DeleteFromDiskController

typedef void *ddbDeleteFromDiskController_t;

typedef void (*ddbDeleteFromDiskControllerWarningCallback_t)(ddbDeleteFromDiskController_t ctl, int shouldCancel);

// deleteFile returns 1 when the file is gone, then its tracks are removed from all playlists. Before `completed` is called the
// playlists are saved, and the user interface is told about the change, unless it was cancelled.
typedef struct {
    void (*warningMessageForCtx) (ddbDeleteFromDiskController_t ctl, ddb_action_context_t ctx, unsigned trackcount, ddbDeleteFromDiskControllerWarningCallback_t callback);
    int (*deleteFile) (ddbDeleteFromDiskController_t ctl, const char *uri);
    void (*completed) (ddbDeleteFromDiskController_t ctl, int cancelled);
} ddbDeleteFromDiskControllerDelegate_t;

ddbDeleteFromDiskController_t ddbDeleteFromDiskControllerAlloc (void);
ddbDeleteFromDiskController_t ddbDeleteFromDiskControllerInitWithPlaylist (ddbDeleteFromDiskController_t ctl, ddb_playlist_t *plt, ddb_action_context_t ctx);
ddbDeleteFromDiskController_t ddbDeleteFromDiskControllerInitWithTrackList (ddbDeleteFromDiskController_t ctl, ddbUtilTrackList_t trackList);
void ddbDeleteFromDiskControllerFree (ddbDeleteFromDiskController_t ctl);

void ddbDeleteFromDiskControllerSetShouldSkipDeletedTracks (ddbDeleteFromDiskController_t ctl, int shouldSkipDeletedTracks);
void ddbDeleteFromDiskControllerSetUserData (ddbDeleteFromDiskController_t ctl, void *userData);
void *ddbDeleteFromDiskControllerGetUserData (ddbDeleteFromDiskController_t ctl);
void ddbDeleteFromDiskControllerRunWithDelegate (ddbDeleteFromDiskController_t ctl, ddbDeleteFromDiskControllerDelegate_t delegate);

// For the completed callback: the files which couldn't be deleted. A file with several tracks counts once.
unsigned ddbDeleteFromDiskControllerGetFailedFileCount (ddbDeleteFromDiskController_t ctl);
// Only the first few of them have a name to show. The rest is "+ N more items".
unsigned ddbDeleteFromDiskControllerGetFailedFileNameCount (ddbDeleteFromDiskController_t ctl);
// The name without the folder. It belongs to the controller, and is valid until ddbDeleteFromDiskControllerFree.
const char *ddbDeleteFromDiskControllerGetFailedFileName (ddbDeleteFromDiskController_t ctl, unsigned index);

#ifdef __cplusplus
}
#endif

#endif /* deletefromdisk_h */
