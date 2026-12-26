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

#import <Foundation/Foundation.h>
#include <deadbeef/deadbeef.h>
#include "deletefromdisk.h"

NS_ASSUME_NONNULL_BEGIN

/// The tracks which a command works on. Keeps references to them and to their playlist.
@interface TrackList : NSObject

@property (nonatomic, readonly) ddb_action_context_t context;
@property (nonatomic, readonly) ddb_playItem_t *_Nonnull *_Nullable tracks;
@property (nonatomic, readonly) int count;
@property (nonatomic, readonly, nullable) ddb_playlist_t *playlist;
/// For the functions of `deletefromdisk.h`
@property (nonatomic, readonly) ddbUtilTrackList_t utilTrackList;

- (instancetype)init NS_UNAVAILABLE;

/// The local files of the playlist, or the selected ones, depending on the context
- (instancetype)initWithPlaylist:(ddb_playlist_t *)playlist context:(ddb_action_context_t)context;

- (instancetype)initWithTracks:(ddb_playItem_t *_Nonnull *_Nullable)tracks
                         count:(int)count
                      playlist:(nullable ddb_playlist_t *)playlist
                       context:(ddb_action_context_t)context
                  currentTrack:(nullable ddb_playItem_t *)currentTrack
               currentTrackIdx:(int)currentTrackIdx;

@end

NS_ASSUME_NONNULL_END
