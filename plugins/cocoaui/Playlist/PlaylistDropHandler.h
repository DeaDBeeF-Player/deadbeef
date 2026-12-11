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

#import <AppKit/AppKit.h>
#include <deadbeef/deadbeef.h>

NS_ASSUME_NONNULL_BEGIN

/// Adds dragged or dropped content to playlists.
@interface PlaylistDropHandler : NSObject

@property (class,nonatomic,readonly) PlaylistDropHandler *sharedInstance;

/// The drag operation to report for the content being dragged, when it's going to be appended to a playlist.
- (NSDragOperation)appendOperationForDraggingInfo:(id<NSDraggingInfo>)draggingInfo;

/// Append the dragged playlist items or files to the end of @c playlist.
/// Returns NO if the pasteboard has nothing which can be appended.
- (BOOL)appendDraggingInfo:(id<NSDraggingInfo>)draggingInfo toPlaylist:(ddb_playlist_t *)playlist;

/// Load files and folders in background, and insert the resulting tracks into @c playlist.
/// @c insertionPoint is called on the main thread, and must return a referenced item to insert after,
/// or NULL to insert at the head. The reference is released by this method.
- (void)addPaths:(NSArray<NSString *> *)paths
      toPlaylist:(ddb_playlist_t *)playlist
  insertionPoint:(ddb_playItem_t * _Nullable (^)(void))insertionPoint;

@end

NS_ASSUME_NONNULL_END
