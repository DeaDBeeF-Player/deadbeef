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
#include "fileuri.h"
#import "TrackList.h"

NS_ASSUME_NONNULL_BEGIN

/// Shows the question or the message in the window, and calls the handler with the answer
typedef void (^TrackFileDeleterAlertPresenter) (NSAlert *alert, NSWindow *_Nullable window, void (^completionHandler) (NSModalResponse response));

/// Deletes the files of tracks, or moves them to the trash, after a question. Main thread only.
@interface TrackFileDeleter : NSObject

/// With the real trash and file system
- (instancetype)init;

- (instancetype)initWithFileOps:(ddb_file_ops_t)fileOps alertPresenter:(TrackFileDeleterAlertPresenter)alertPresenter NS_DESIGNATED_INITIALIZER;

/// Does nothing without tracks, or while another deletion is running. Tracks whose files are gone leave all playlists, which are
/// saved then. Files which couldn't be deleted are reported with one alert at the end, after the completion was called.
- (void)deleteFilesOfTracks:(TrackList *)tracks window:(nullable NSWindow *)window completion:(nullable void (^)(BOOL cancelled))completion;

@end

NS_ASSUME_NONNULL_END
