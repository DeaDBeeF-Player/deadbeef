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

#import <Cocoa/Cocoa.h>
#include <deadbeef/deadbeef.h>

NS_ASSUME_NONNULL_BEGIN

/// The commands for a playlist which the menus, the tabs and the actions for hotkeys share. Main thread only.
@interface PlaylistCommands : NSObject

@property (nonatomic, class, readonly) PlaylistCommands *sharedInstance;

/// Asks whether to remove the playlist with this title. Tests replace it.
@property (nonatomic, copy) void (^confirmRemoval) (NSString *title, NSWindow *_Nullable window, void (^completion) (BOOL confirmed));

/// Asks in the window, then removes the playlist. The completion is called only if it was removed.
- (void)removePlaylist:(ddb_playlist_t *)playlist window:(nullable NSWindow *)window completion:(nullable void (^)(void))completion;

/// Removes the tracks which are not selected. Does nothing without a selection: it would empty the playlist.
- (void)cropPlaylistToSelection:(ddb_playlist_t *)playlist;

/// Shows the popover with the name. The completion is called only if the playlist was renamed.
- (void)renamePlaylist:(ddb_playlist_t *)playlist relativeToRect:(NSRect)rect ofView:(NSView *)view preferredEdge:(NSRectEdge)preferredEdge completion:(nullable void (^)(void))completion;

@end

NS_ASSUME_NONNULL_END
