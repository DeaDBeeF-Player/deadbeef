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

#import "TrackList.h"

@implementation TrackList

- (instancetype)initWithUtilTrackList:(ddbUtilTrackList_t)utilTrackList context:(ddb_action_context_t)context {
    self = [super init];
    if (self != nil) {
        _utilTrackList = utilTrackList;
        _context = context;
    }
    return self;
}

- (instancetype)initWithPlaylist:(ddb_playlist_t *)playlist context:(ddb_action_context_t)context {
    return [self initWithUtilTrackList:ddbUtilTrackListInitWithPlaylist (ddbUtilTrackListAlloc (), playlist, context) context:context];
}

- (instancetype)initWithTracks:(ddb_playItem_t **)tracks count:(int)count playlist:(ddb_playlist_t *)playlist context:(ddb_action_context_t)context currentTrack:(ddb_playItem_t *)currentTrack currentTrackIdx:(int)currentTrackIdx {
    ddbUtilTrackList_t list = ddbUtilTrackListInitWithWithTracks (ddbUtilTrackListAlloc (), playlist, context, tracks, (unsigned)count, currentTrack, currentTrackIdx);
    return [self initWithUtilTrackList:list context:context];
}

- (void)dealloc {
    if (_utilTrackList != NULL) {
        ddbUtilTrackListFree (_utilTrackList);
    }
}

- (ddb_playItem_t **)tracks {
    return ddbUtilTrackListGetTracks (self.utilTrackList);
}

- (int)count {
    return (int)ddbUtilTrackListGetTrackCount (self.utilTrackList);
}

- (ddb_playlist_t *)playlist {
    return ddbUtilTrackListGetPlaylist (self.utilTrackList);
}

@end
