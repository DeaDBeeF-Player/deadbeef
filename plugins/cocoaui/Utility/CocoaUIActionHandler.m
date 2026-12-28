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

#import "AppDelegate.h"
#import "CocoaUIActionHandler.h"
#import "MenuBarVisibility.h"
#import "PlaylistCommands.h"
#import "TrackCommands.h"

@interface CocoaUIActionHandler ()

@property (nonatomic, weak) AppDelegate *appDelegate;

@end

@implementation CocoaUIActionHandler

- (instancetype)initWithAppDelegate:(AppDelegate *)appDelegate {
    self = [super init];
    if (self != nil) {
        _appDelegate = appDelegate;
    }
    return self;
}

/// The main window, shown and in front. Nil if another question is open: then the action does nothing.
- (NSWindow *)windowForQuestion {
    NSWindow *window = self.appDelegate.mainWindow.window;
    if (NSApp.modalWindow != nil || window.attachedSheet != nil) {
        return nil;
    }
    [self.appDelegate setMainWindowVisible:YES];
    return window;
}

#pragma mark - Tracks

- (void)scanReplayGainOfTracks:(TrackList *)tracks mode:(ddb_rg_scan_mode_t)mode filter:(DdbReplayGainTrackFilter)filter {
    [TrackCommands.sharedInstance scanReplayGainOfTracks:tracks mode:mode filter:filter];
}

- (void)removeReplayGainOfTracks:(TrackList *)tracks {
    [TrackCommands.sharedInstance removeReplayGainOfTracks:tracks];
}

- (void)convertTracks:(TrackList *)tracks {
    if (NSApp.modalWindow == nil) {
        [TrackCommands.sharedInstance convertTracks:tracks];
    }
}

- (void)deleteFilesOfTracks:(TrackList *)tracks {
    NSWindow *window = [self windowForQuestion];
    if (window != nil) {
        [TrackCommands.sharedInstance deleteFilesOfTracks:tracks window:window completion:nil];
    }
}

#pragma mark - Media library

- (void)refreshMediaLibrary {
    MediaLibraryManager *manager = self.appDelegate.mediaLibraryManager;
    if (manager.medialibPlugin != NULL && manager.source != NULL) {
        manager.medialibPlugin->refresh (manager.source);
    }
}

#pragma mark - Playlists

- (void)cropPlaylistToSelection:(ddb_playlist_t *)playlist {
    [PlaylistCommands.sharedInstance cropPlaylistToSelection:playlist];
}

- (void)removePlaylist:(ddb_playlist_t *)playlist {
    NSWindow *window = [self windowForQuestion];
    if (window != nil) {
        [PlaylistCommands.sharedInstance removePlaylist:playlist window:window completion:nil];
    }
}

- (void)renamePlaylist:(ddb_playlist_t *)playlist {
    NSWindow *window = [self windowForQuestion];
    if (window == nil) {
        return;
    }
    // There may be no tab to show the popover at: it is at the top of the window, below the toolbar
    NSView *view = window.contentView;
    NSRect rect = [view convertRect:window.contentLayoutRect fromView:nil];
    CGFloat top = view.flipped ? NSMinY (rect) : NSMaxY (rect) - 1;
    [PlaylistCommands.sharedInstance renamePlaylist:playlist
                                     relativeToRect:NSMakeRect (NSMidX (rect), top, 1, 1)
                                             ofView:view
                                      preferredEdge:view.flipped ? NSRectEdgeMaxY : NSRectEdgeMinY
                                         completion:nil];
}

#pragma mark - Windows

- (void)setMainWindowVisible:(BOOL)visible {
    [self.appDelegate setMainWindowVisible:visible];
}

- (void)setEqualizerVisible:(BOOL)visible {
    [self.appDelegate setEqualizerWindowVisible:visible];
}

- (void)toggleMenuBar {
    MenuBarVisibility.visible = !MenuBarVisibility.visible;
}

@end
