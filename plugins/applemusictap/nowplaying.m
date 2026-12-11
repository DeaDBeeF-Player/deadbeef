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

// The track information comes from the notification which the Music app posts on changes.
// It's not documented by Apple, but needs no permission from the user.
// There's no way to ask for the current track, so the information appears on the next change.

#import "nowplaying.h"

#define PLACEHOLDER_TITLE "Apple Music (live)"

typedef struct {
    const char *key; // DeaDBeeF metadata key
    const char *notification_key;
} tap_field_t;

static const tap_field_t fields[] = {
    { "title", "Name" },
    { "artist", "Artist" },
    { "album", "Album" },
    { "album artist", "Album Artist" },
    { "composer", "Composer" },
    { "genre", "Genre" },
    { "year", "Year" },
    { "track", "Track Number" },
    { "numtracks", "Track Count" },
    { "disc", "Disc Number" },
    { "numdiscs", "Disc Count" },
    { "grouping", "Grouping" },
    { "compilation", "Compilation" },
    { "rating", "Rating" },
};

#define FIELD_COUNT (sizeof (fields) / sizeof (fields[0]))

// Converts a value to the form used in DeaDBeeF, returns nil for an unset value.
static NSString *_Nullable
tap_field_value (const char *key, id _Nullable value) {
    NSString *string = [value description];
    if (!string.length) {
        return nil;
    }
    if (!strcmp (key, "compilation")) {
        return string.boolValue ? @"1" : nil;
    }
    if (!strcmp (key, "rating")) {
        // Music uses 0..100
        int stars = string.intValue / 20;
        return stars > 0 ? @(stars).stringValue : nil;
    }
    // numeric fields are 0 when not set
    static const char *numeric[] = { "year", "track", "numtracks", "disc", "numdiscs" };
    for (size_t i = 0; i < sizeof (numeric) / sizeof (numeric[0]); i++) {
        if (!strcmp (key, numeric[i]) && string.intValue == 0) {
            return nil;
        }
    }
    return string;
}

@implementation TapNowPlaying {
    // accessed on the main thread only
    DB_functions_t *_api;
    DB_playItem_t *_item;
    BOOL _observing;
    NSDictionary<NSString *, NSString *> *_currentTrack; // the latest known track of Music
    NSDictionary<NSString *, NSString *> *_itemTrack; // what the item currently has
    float _songStartPosition;
    time_t _songStartTime;
}

+ (TapNowPlaying *)sharedInstance {
    static TapNowPlaying *instance;
    static dispatch_once_t once;
    dispatch_once (&once, ^{
        instance = [TapNowPlaying new];
    });
    return instance;
}

- (void)followItem:(DB_playItem_t *)item api:(DB_functions_t *)api {
    api->pl_item_ref (item);
    dispatch_async (dispatch_get_main_queue (), ^{
        [self releaseItem];
        self->_api = api;
        self->_item = item;
        self->_songStartPosition = 0;
        self->_songStartTime = time (NULL);
        [self startObserving];
        // the item may have been saved with the metadata of an old song
        [self writeMetadata:self->_currentTrack];
        [self notifyContentChanged];
    });
}

- (void)unfollowItem:(DB_playItem_t *)item {
    dispatch_async (dispatch_get_main_queue (), ^{
        if (self->_item == item) {
            [self releaseItem];
        }
    });
}

// The observer is never removed, to keep knowing the current track while nothing is followed.
- (void)startObserving {
    if (_observing) {
        return;
    }
    _observing = YES;
    // deliver immediately: by default, notifications are held back while the app is in background
    [NSDistributedNotificationCenter.defaultCenter addObserver:self
                                                      selector:@selector(playerInfoChanged:)
                                                          name:@"com.apple.Music.playerInfo"
                                                        object:nil
                                            suspensionBehavior:NSNotificationSuspensionBehaviorDeliverImmediately];
}

- (void)releaseItem {
    if (_item == NULL) {
        return;
    }
    [self writeMetadata:nil];
    [self notifyContentChanged];
    _api->pl_item_unref (_item);
    _item = NULL;
}

- (void)playerInfoChanged:(NSNotification *)notification {
    NSDictionary *userInfo = notification.userInfo;
    NSMutableDictionary<NSString *, NSString *> *track = [NSMutableDictionary new];
    if (![userInfo[@"Player State"] isEqual:@"Stopped"]) {
        for (size_t i = 0; i < FIELD_COUNT; i++) {
            track[@(fields[i].key)] = tap_field_value (fields[i].key, userInfo[@(fields[i].notification_key)]);
        }
    }
    _currentTrack = track[@"title"] ? [track copy] : nil;
    [self applyTrack:_currentTrack];
}

// nil restores the placeholder
- (void)writeMetadata:(nullable NSDictionary<NSString *, NSString *> *)track {
    _api->pl_lock ();
    for (size_t i = 0; i < FIELD_COUNT; i++) {
        NSString *value = track[@(fields[i].key)];
        if (value) {
            _api->pl_replace_meta (_item, fields[i].key, value.UTF8String);
        }
        else {
            _api->pl_delete_meta (_item, fields[i].key);
        }
    }
    if (!track) {
        _api->pl_replace_meta (_item, "title", PLACEHOLDER_TITLE);
    }
    _api->pl_unlock ();
    _itemTrack = track;
}

- (void)applyTrack:(nullable NSDictionary<NSString *, NSString *> *)track {
    if (_item == NULL || track == _itemTrack || [track isEqualToDictionary:_itemTrack]) {
        return;
    }

    BOOL songChanged = NO;
    for (NSString *key in @[ @"title", @"artist", @"album" ]) {
        NSString *prev = _itemTrack[key];
        NSString *next = track[key];
        if (prev != next && ![prev isEqualToString:next]) {
            songChanged = YES;
        }
    }

    // the events carry the previous song as a separate item
    DB_playItem_t *from = _api->pl_item_alloc ();
    _api->pl_items_copy_junk (_item, from, from);

    [self writeMetadata:track];

    DB_playItem_t *playing = _api->streamer_get_playing_track_safe ();
    if (songChanged && track != nil && playing == _item) {
        [self sendSongChangedFrom:from];
    }
    if (playing) {
        _api->pl_item_unref (playing);
    }
    _api->pl_item_unref (from);

    [self notifyContentChanged];
}

// Same sequence of events as the decoders send when a network stream moves to the next song
- (void)sendSongChangedFrom:(DB_playItem_t *)from {
    float position = _api->streamer_get_playpos ();

    ddb_event_trackchange_t *change = (ddb_event_trackchange_t *)_api->event_alloc (DB_EV_SONGCHANGED);
    change->from = from;
    change->to = _item;
    change->playtime = MAX (0, position - _songStartPosition);
    change->started_timestamp = _songStartTime;
    _api->pl_item_ref (change->from);
    _api->pl_item_ref (change->to);
    _api->event_send ((ddb_event_t *)change, 0, 0);

    _songStartPosition = position;
    _songStartTime = time (NULL);

    [self sendTrackEvent:DB_EV_SONGSTARTED];
}

- (void)sendTrackEvent:(uint32_t)type {
    ddb_event_track_t *event = (ddb_event_track_t *)_api->event_alloc (type);
    event->track = _item;
    _api->pl_item_ref (event->track);
    _api->event_send ((ddb_event_t *)event, 0, 0);
}

- (void)notifyContentChanged {
    [self sendTrackEvent:DB_EV_TRACKINFOCHANGED];
    _api->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

@end
