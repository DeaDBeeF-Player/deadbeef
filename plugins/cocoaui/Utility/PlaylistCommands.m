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

#import "DeletePlaylistConfirmationController.h"
#import "Localization.h"
#import "PlaylistCommands.h"
#import "RenamePlaylistViewController.h"
#import "UndoIntegration.h"

extern DB_functions_t *deadbeef;

static NSString *
_title_of_playlist (ddb_playlist_t *playlist) {
    int l = deadbeef->plt_get_title (playlist, NULL, 0);
    char buf[l + 1];
    deadbeef->plt_get_title (playlist, buf, (int)sizeof (buf));
    return @(buf) ?: @"";
}

@interface PlaylistCommands () <RenamePlaylistViewControllerDelegate, NSPopoverDelegate>

@property (nonatomic, nullable) NSPopover *renamePopover;
@property (nonatomic, nullable) ddb_playlist_t *renamedPlaylist;
@property (nonatomic, copy, nullable) void (^renameCompletion) (void);

@end

@implementation PlaylistCommands

+ (PlaylistCommands *)sharedInstance {
    static PlaylistCommands *instance;
    static dispatch_once_t onceToken;
    dispatch_once (&onceToken, ^{
        instance = [PlaylistCommands new];
    });
    return instance;
}

- (instancetype)init {
    self = [super init];
    if (self != nil) {
        _confirmRemoval = ^(NSString *title, NSWindow *window, void (^completion) (BOOL confirmed)) {
            DeletePlaylistConfirmationController *controller = [DeletePlaylistConfirmationController new];
            controller.window = window;
            controller.title = title;
            [controller runWithCompletion:completion];
        };
    }
    return self;
}

- (void)dealloc {
    if (_renamedPlaylist != NULL) {
        deadbeef->plt_unref (_renamedPlaylist);
    }
}

#pragma mark - Remove

- (void)removePlaylist:(ddb_playlist_t *)playlist window:(NSWindow *)window completion:(void (^)(void))completion {
    deadbeef->plt_ref (playlist);
    self.confirmRemoval (_title_of_playlist (playlist), window, ^(BOOL confirmed) {
        // The playlists may have changed since the question was shown
        int idx = confirmed ? deadbeef->plt_get_idx (playlist) : -1;
        deadbeef->plt_unref (playlist);
        if (idx == -1) {
            return;
        }
        deadbeef->plt_remove (idx);
        if (completion != nil) {
            completion ();
        }
    });
}

#pragma mark - Crop

- (void)cropPlaylistToSelection:(ddb_playlist_t *)playlist {
    if (deadbeef->plt_getselcount (playlist) == 0) {
        return;
    }
    deadbeef->plt_crop_selected (playlist);
    deadbeef->plt_save_config (playlist);
    deadbeef->sendmessage (DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

#pragma mark - Rename

- (void)setRenamedPlaylist:(ddb_playlist_t *)renamedPlaylist {
    if (renamedPlaylist != NULL) {
        deadbeef->plt_ref (renamedPlaylist);
    }
    if (_renamedPlaylist != NULL) {
        deadbeef->plt_unref (_renamedPlaylist);
    }
    _renamedPlaylist = renamedPlaylist;
}

- (void)renamePlaylist:(ddb_playlist_t *)playlist relativeToRect:(NSRect)rect ofView:(NSView *)view preferredEdge:(NSRectEdge)preferredEdge completion:(void (^)(void))completion {
    [self.renamePopover close];

    NSPopover *popover = [NSPopover new];
    popover.behavior = NSPopoverBehaviorTransient;
    popover.delegate = self;

    RenamePlaylistViewController *viewController = [RenamePlaylistViewController new];
    viewController.name = _title_of_playlist (playlist);
    viewController.popover = popover;
    viewController.delegate = self;
    popover.contentViewController = viewController;

    self.renamePopover = popover;
    self.renamedPlaylist = playlist;
    self.renameCompletion = completion;

    [popover showRelativeToRect:rect ofView:view preferredEdge:preferredEdge];
}

- (void)renamePlaylist:(RenamePlaylistViewController *)viewController doneWithName:(NSString *)name {
    ddb_playlist_t *plt = self.renamedPlaylist;
    if (viewController.popover != self.renamePopover || plt == NULL || deadbeef->plt_get_idx (plt) == -1) {
        return;
    }
    ddb_undo->set_action_name (_("Rename Playlist"));
    deadbeef->plt_set_title (plt, name.UTF8String);
    deadbeef->plt_save_config (plt);
    if (self.renameCompletion != nil) {
        self.renameCompletion ();
    }
}

- (void)popoverDidClose:(NSNotification *)notification {
    if (notification.object != self.renamePopover) {
        return; // another one is open already
    }
    self.renamePopover = nil;
    self.renamedPlaylist = NULL;
    self.renameCompletion = nil;
}

@end
