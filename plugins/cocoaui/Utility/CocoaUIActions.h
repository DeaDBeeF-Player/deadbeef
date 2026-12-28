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
#import "ReplayGainTrackFilter.h"
#import "TrackList.h"
#include "rg_scanner.h"

NS_ASSUME_NONNULL_BEGIN

/// Does what the actions are for. Always called on the main thread.
@protocol CocoaUIActionPerformer <NSObject>

- (void)scanReplayGainOfTracks:(TrackList *)tracks mode:(ddb_rg_scan_mode_t)mode filter:(DdbReplayGainTrackFilter)filter;
- (void)removeReplayGainOfTracks:(TrackList *)tracks;
- (void)convertTracks:(TrackList *)tracks;
/// Asks first
- (void)deleteFilesOfTracks:(TrackList *)tracks;
- (void)refreshMediaLibrary;
/// Does nothing without a selection
- (void)cropPlaylistToSelection:(ddb_playlist_t *)playlist;
/// Asks first
- (void)removePlaylist:(ddb_playlist_t *)playlist;
/// Asks for the name
- (void)renamePlaylist:(ddb_playlist_t *)playlist;
- (void)setMainWindowVisible:(BOOL)visible;
- (void)setEqualizerVisible:(BOOL)visible;
- (void)toggleMenuBar;

@end

/// The actions which the plugin offers for hotkeys. They have the names and the titles of the same actions of GTKUI.
/// The commands are in the menus already: no action has DB_ACTION_ADD_MENU.
@interface CocoaUIActions : NSObject

/// Set on the main thread. The actions do nothing without it.
@property (nonatomic, class, nullable) id<CocoaUIActionPerformer> performer;

@end

/// For `get_actions` of the plugin. The actions can be run on any thread.
DB_plugin_action_t *
CocoaUIGetActions (ddb_playItem_t *_Nullable track);

NS_ASSUME_NONNULL_END
