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
#import "ReplayGainTrackFilter.h"
#import "TrackList.h"
#include "rg_scanner.h"

NS_ASSUME_NONNULL_BEGIN

/// The commands for tracks which the context menus and the actions for hotkeys share. Main thread only.
@interface TrackCommands : NSObject

@property (nonatomic, class, readonly) TrackCommands *sharedInstance;

/// Scans those of the tracks which pass the filter
- (void)scanReplayGainOfTracks:(TrackList *)tracks mode:(ddb_rg_scan_mode_t)mode filter:(DdbReplayGainTrackFilter)filter;

- (void)removeReplayGainOfTracks:(TrackList *)tracks;

/// Opens the converter window
- (void)convertTracks:(TrackList *)tracks;

/// Asks in the window, unless this is turned off in the settings
- (void)deleteFilesOfTracks:(TrackList *)tracks window:(nullable NSWindow *)window completion:(nullable void (^)(BOOL cancelled))completion;

/// Shows the files in the file manager. Asks in the window first if that would open many windows of it.
- (void)showFilesOfTracks:(TrackList *)tracks window:(nullable NSWindow *)window;

@end

NS_ASSUME_NONNULL_END
