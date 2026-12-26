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
#import "TrackList.h"

NS_ASSUME_NONNULL_BEGIN

/// Shows the question in the window, and calls the handler with the answer
typedef void (^FileManagerOpenerAlertPresenter) (NSAlert *alert, NSWindow *_Nullable window, void (^completionHandler) (NSModalResponse response));

/// Shows the files in the file manager
typedef void (^FileManagerOpenerFilePresenter) (NSArray<NSURL *> *files);

/// Shows the files of tracks in the file manager, after a question if that would open many windows. Main thread only.
@interface FileManagerOpener : NSObject

/// With the real file manager
- (instancetype)init;

/// windowPerFile: whether the file manager opens a window for each file, or one for each folder
- (instancetype)initWithWindowPerFile:(BOOL)windowPerFile
                       alertPresenter:(FileManagerOpenerAlertPresenter)alertPresenter
                        filePresenter:(FileManagerOpenerFilePresenter)filePresenter NS_DESIGNATED_INITIALIZER;

/// Does nothing if none of the tracks is a local file. A file of several tracks counts once.
- (void)showFilesOfTracks:(TrackList *)tracks window:(nullable NSWindow *)window;

@end

NS_ASSUME_NONNULL_END
