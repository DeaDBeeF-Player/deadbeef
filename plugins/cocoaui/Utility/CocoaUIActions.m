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

#import "CocoaUIActions.h"
#import "DdbPlatform.h"

extern DB_functions_t *deadbeef;

static id<CocoaUIActionPerformer> _performer;

@implementation CocoaUIActions

+ (id<CocoaUIActionPerformer>)performer {
    return _performer;
}

+ (void)setPerformer:(id<CocoaUIActionPerformer>)performer {
    _performer = performer;
}

@end

#pragma mark - What the actions work on

static TrackList *
_playing_track_list (void) {
    ddb_playItem_t *track = deadbeef->streamer_get_playing_track_safe ();
    if (track == NULL) {
        return nil;
    }
    TrackList *result = nil;
    deadbeef->pl_lock ();
    BOOL isLocal = deadbeef->is_local_file (deadbeef->pl_find_meta (track, ":URI"));
    deadbeef->pl_unlock ();
    if (isLocal) {
        ddb_playlist_t *plt = deadbeef->pl_get_playlist (track); // not always the current one
        int idx = plt != NULL ? deadbeef->plt_get_item_idx (plt, track, PL_MAIN) : -1;
        result = [[TrackList alloc] initWithTracks:&track count:1 playlist:plt context:DDB_ACTION_CTX_NOWPLAYING currentTrack:track currentTrackIdx:idx];
        if (plt != NULL) {
            deadbeef->plt_unref (plt);
        }
    }
    deadbeef->pl_item_unref (track);
    return result;
}

/// The local files to work on at this moment, nil if there are none
static TrackList *
_track_list_for_context (ddb_action_context_t context) {
    if (context == DDB_ACTION_CTX_NOWPLAYING) {
        return _playing_track_list ();
    }
    if (context != DDB_ACTION_CTX_SELECTION && context != DDB_ACTION_CTX_PLAYLIST) {
        return nil;
    }
    ddb_playlist_t *plt = deadbeef->action_get_playlist ();
    if (plt == NULL) {
        return nil;
    }
    TrackList *result = [[TrackList alloc] initWithPlaylist:plt context:context];
    deadbeef->plt_unref (plt);
    return result.count != 0 ? result : nil;
}

static int
_perform (void (^block) (id<CocoaUIActionPerformer> performer)) {
    dispatch_async (dispatch_get_main_queue (), ^{
        if (_performer != nil) {
            block (_performer);
        }
    });
    return 0;
}

/// The tracks are looked up now, and stay referenced until the block has run
static int
_perform_with_tracks (ddb_action_context_t context, void (^block) (id<CocoaUIActionPerformer> performer, TrackList *tracks)) {
    @autoreleasepool { // the threads of the core have none
        TrackList *tracks = _track_list_for_context (context);
        if (tracks == nil) {
            return 0;
        }
        return _perform (^(id<CocoaUIActionPerformer> performer) {
            block (performer, tracks);
        });
    }
}

#pragma mark - ReplayGain

static int
_scan_replay_gain (ddb_action_context_t context, ddb_rg_scan_mode_t mode, DdbReplayGainTrackFilter filter) {
    return _perform_with_tracks (context, ^(id<CocoaUIActionPerformer> performer, TrackList *tracks) {
        [performer scanReplayGainOfTracks:tracks mode:mode filter:filter];
    });
}

static int
_rg_scan_per_file (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _scan_replay_gain (context, DDB_RG_SCAN_MODE_TRACK, DdbReplayGainTrackFilterAll);
}

static int
_rg_scan_per_file_if_not_scanned (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _scan_replay_gain (context, DDB_RG_SCAN_MODE_TRACK, DdbReplayGainTrackFilterWithoutTrackGain);
}

static int
_rg_scan_as_album (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _scan_replay_gain (context, DDB_RG_SCAN_MODE_SINGLE_ALBUM, DdbReplayGainTrackFilterAll);
}

static int
_rg_scan_as_albums (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _scan_replay_gain (context, DDB_RG_SCAN_MODE_ALBUMS_FROM_TAGS, DdbReplayGainTrackFilterAll);
}

static int
_rg_remove_info (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform_with_tracks (context, ^(id<CocoaUIActionPerformer> performer, TrackList *tracks) {
        [performer removeReplayGainOfTracks:tracks];
    });
}

#pragma mark - Files

static int
_convert (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform_with_tracks (context, ^(id<CocoaUIActionPerformer> performer, TrackList *tracks) {
        [performer convertTracks:tracks];
    });
}

static int
_delete_from_disk (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform_with_tracks (context, ^(id<CocoaUIActionPerformer> performer, TrackList *tracks) {
        [performer deleteFilesOfTracks:tracks];
    });
}

#pragma mark - Media library and playback

static int
_refresh_media_library (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform (^(id<CocoaUIActionPerformer> performer) {
        [performer refreshMediaLibrary];
    });
}

/// In the order of GTKUI, like the shuffle modes
static int
_cycle_repeat (DB_plugin_action_t *action, ddb_action_context_t context) {
    switch (deadbeef->streamer_get_repeat ()) {
    case DDB_REPEAT_ALL:
        deadbeef->streamer_set_repeat (DDB_REPEAT_SINGLE);
        break;
    case DDB_REPEAT_SINGLE:
        deadbeef->streamer_set_repeat (DDB_REPEAT_OFF);
        break;
    case DDB_REPEAT_OFF:
        deadbeef->streamer_set_repeat (DDB_REPEAT_ALL);
        break;
    }
    return 0;
}

static int
_cycle_shuffle (DB_plugin_action_t *action, ddb_action_context_t context) {
    switch (deadbeef->streamer_get_shuffle ()) {
    case DDB_SHUFFLE_OFF:
        deadbeef->streamer_set_shuffle (DDB_SHUFFLE_TRACKS);
        break;
    case DDB_SHUFFLE_TRACKS:
        deadbeef->streamer_set_shuffle (DDB_SHUFFLE_ALBUMS);
        break;
    case DDB_SHUFFLE_ALBUMS:
        deadbeef->streamer_set_shuffle (DDB_SHUFFLE_RANDOM);
        break;
    case DDB_SHUFFLE_RANDOM:
        deadbeef->streamer_set_shuffle (DDB_SHUFFLE_OFF);
        break;
    }
    return 0;
}

#pragma mark - The current playlist

/// The playlist which is the current one now, also if another one is when the block runs
static int
_perform_with_current_playlist (void (^block) (id<CocoaUIActionPerformer> performer, ddb_playlist_t *playlist)) {
    ddb_playlist_t *plt = deadbeef->plt_get_curr ();
    if (plt == NULL) {
        return 0;
    }
    dispatch_async (dispatch_get_main_queue (), ^{
        if (_performer != nil) {
            block (_performer, plt);
        }
        deadbeef->plt_unref (plt);
    });
    return 0;
}

static int
_crop_selected (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform_with_current_playlist (^(id<CocoaUIActionPerformer> performer, ddb_playlist_t *playlist) {
        [performer cropPlaylistToSelection:playlist];
    });
}

static int
_remove_current_playlist (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform_with_current_playlist (^(id<CocoaUIActionPerformer> performer, ddb_playlist_t *playlist) {
        [performer removePlaylist:playlist];
    });
}

static int
_rename_current_playlist (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform_with_current_playlist (^(id<CocoaUIActionPerformer> performer, ddb_playlist_t *playlist) {
        [performer renamePlaylist:playlist];
    });
}

#pragma mark - Windows

static int
_show_player_window (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform (^(id<CocoaUIActionPerformer> performer) {
        [performer setMainWindowVisible:YES];
    });
}

static int
_hide_player_window (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform (^(id<CocoaUIActionPerformer> performer) {
        [performer setMainWindowVisible:NO];
    });
}

static int
_show_equalizer (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform (^(id<CocoaUIActionPerformer> performer) {
        [performer setEqualizerVisible:YES];
    });
}

static int
_hide_equalizer (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform (^(id<CocoaUIActionPerformer> performer) {
        [performer setEqualizerVisible:NO];
    });
}

static int
_toggle_menu_bar (DB_plugin_action_t *action, ddb_action_context_t context) {
    return _perform (^(id<CocoaUIActionPerformer> performer) {
        [performer toggleMenuBar];
    });
}

#pragma mark - The list

static DB_plugin_action_t _actions[] = {
    {
        .title = "ReplayGain/Scan Per-File Track Gain If Not Scanned",
        .name = "scan_all_tracks_without_Rg",
        .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS,
        .callback2 = _rg_scan_per_file_if_not_scanned,
    },
    {
        .title = "ReplayGain/Scan Per-File Track Gain",
        .name = "rg_scan_perfile_track_gain",
        .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS,
        .callback2 = _rg_scan_per_file,
    },
    {
        .title = "ReplayGain/Scan Selection as Single Album",
        .name = "rg_scan_selection_as_album",
        .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS,
        .callback2 = _rg_scan_as_album,
    },
    {
        .title = "ReplayGain/Scan Selection as Albums (By Tags)",
        .name = "rg_scan_selection_as_albums",
        .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS,
        .callback2 = _rg_scan_as_albums,
    },
    {
        .title = "ReplayGain/Remove ReplayGain Information",
        .name = "rg_remove_info",
        .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS,
        .callback2 = _rg_remove_info,
    },
    {
        .title = "Convert",
        .name = "convert",
        .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS,
        .callback2 = _convert,
    },
    {
        .title = "Delete from Disk",
        .name = "delete_from_disk",
        .flags = DB_ACTION_SINGLE_TRACK | DB_ACTION_MULTIPLE_TRACKS,
        .callback2 = _delete_from_disk,
    },
    {
        .title = "Refresh Media Library",
        .name = "medialib_refresh",
        .flags = DB_ACTION_COMMON,
        .callback2 = _refresh_media_library,
    },
    {
        .title = "Playback/Cycle Repeat Mode",
        .name = "loop_cycle",
        .flags = DB_ACTION_COMMON,
        .callback2 = _cycle_repeat,
    },
    {
        .title = "Playback/Cycle Shuffle Mode",
        .name = "order_cycle",
        .flags = DB_ACTION_COMMON,
        .callback2 = _cycle_shuffle,
    },
    {
        .title = "Edit/Crop Selected",
        .name = "crop_selected",
        .flags = DB_ACTION_COMMON,
        .callback2 = _crop_selected,
    },
    {
        .title = "File/Remove Current Playlist",
        .name = "remove_current_playlist",
        .flags = DB_ACTION_COMMON,
        .callback2 = _remove_current_playlist,
    },
    {
        .title = "File/Rename Current Playlist",
        .name = "rename_current_playlist",
        .flags = DB_ACTION_COMMON,
        .callback2 = _rename_current_playlist,
    },
    {
        .title = "View/Show Equalizer",
        .name = "show_eq",
        .flags = DB_ACTION_COMMON,
        .callback2 = _show_equalizer,
    },
    {
        .title = "View/Hide Equalizer",
        .name = "hide_eq",
        .flags = DB_ACTION_COMMON,
        .callback2 = _hide_equalizer,
    },
    {
        .title = "View/Show Player Window",
        .name = "show_player_window",
        .flags = DB_ACTION_COMMON,
        .callback2 = _show_player_window,
    },
    {
        .title = "View/Hide Player Window",
        .name = "hide_player_window",
        .flags = DB_ACTION_COMMON,
        .callback2 = _hide_player_window,
    },
    // The last one: left out where the menu bar can't be hidden
    {
        .title = "View/Show\\/Hide Menu",
        .name = "toggle_menu",
        .flags = DB_ACTION_COMMON,
        .callback2 = _toggle_menu_bar,
    },
};

DB_plugin_action_t *
CocoaUIGetActions (ddb_playItem_t *track) {
    static dispatch_once_t onceToken;
    dispatch_once (&onceToken, ^{
        size_t count = sizeof (_actions) / sizeof (_actions[0]);
        if (!DdbMenuBarCanBeHidden) {
            count--;
        }
        for (size_t i = 0; i + 1 < count; i++) {
            _actions[i].next = &_actions[i + 1];
        }
    });
    return _actions;
}
