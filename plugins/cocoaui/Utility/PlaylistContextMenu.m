//
//  PlaylistContextMenu.m
//  deadbeef
//
//  Created by Oleksiy Yakovenko on 21/11/2021.
//  Copyright © 2021 Oleksiy Yakovenko. All rights reserved.
//

#include <deadbeef/deadbeef.h>
#import "DdbShared.h"
#import "Localization.h"
#import "NSMenu+ActionItems.h"
#import "PlaylistCommands.h"
#import "PlaylistContextMenu.h"

extern DB_functions_t *deadbeef;

@interface PlaylistContextMenu()

@property (nonatomic) ddb_playlist_t *playlist;
@property (nonatomic) NSMenuItem *autosortPlaylistItem;

@end

@implementation PlaylistContextMenu

- (void)cleanup {
    [super cleanup];
    self.playlist = NULL;
}

- (void)setPlaylist:(ddb_playlist_t *)playlist {
    if (_playlist != NULL) {
        deadbeef->plt_unref (_playlist);
    }
    _playlist = playlist;
    if (_playlist != NULL) {
        deadbeef->plt_ref (_playlist);
    }

}

- (void)updateWithPlaylist:(ddb_playlist_t *)playlist {
    [self removeAllItems];

    self.playlist = playlist;
    [self update:playlist actionContext:DDB_ACTION_CTX_PLAYLIST];

    [self insertItemWithTitle:_(@"Add New Playlist") action:@selector(addNewPlaylist:) keyEquivalent:@"" atIndex:0].target = self;
    if (playlist != NULL) {
        [self insertItemWithTitle:_(@"Rename Playlist") action:@selector(renamePlaylistAction:) keyEquivalent:@"" atIndex:0].target = self;

        [self insertItemWithTitle:_(@"Delete Playlist") action:@selector(closePlaylist:) keyEquivalent:@"" atIndex:1].target = self;

        if (playlist != NULL) {
            self.autosortPlaylistItem = [[NSMenuItem alloc] initWithTitle:_(@"Autosort") action:nil keyEquivalent:@""];
            NSMenu *autosortMenu = [[NSMenu alloc] initWithTitle:_(@"Autosort")];
            // The tags are the values of "autosort_enabled"
            [self addAutosortItemWithTitle:_(@"Off") tag:0 toMenu:autosortMenu];
            [self addAutosortItemWithTitle:_(@"Entire Playlist") tag:1 toMenu:autosortMenu];
            [self addAutosortItemWithTitle:_(@"Only New Tracks") tag:2 toMenu:autosortMenu];
            self.autosortPlaylistItem.submenu = autosortMenu;
            [self updateAutosort];
            [self insertItem:self.autosortPlaylistItem atIndex:2];
        }

        [self insertItem:NSMenuItem.separatorItem atIndex:3];

        [self addItem:NSMenuItem.separatorItem];
    }
}

- (void)addAutosortItemWithTitle:(NSString *)title tag:(NSInteger)tag toMenu:(NSMenu *)menu {
    NSMenuItem *item = [menu addItemWithTitle:title action:@selector(autosortAction:) keyEquivalent:@""];
    item.target = self;
    item.tag = tag;
    if (tag != 0) {
        // (not on the item with the submenu, which it would cover)
        item.toolTip = _(@"Re-apply the last sort you chose every time when adding new files to this playlist");
    }
}

- (void)updateAutosort {
    if (self.playlist != NULL) {
        int autosort = deadbeef->plt_find_meta_int (self.playlist, "autosort_enabled", 0);
        if (autosort != 0 && autosort != 2) {
            autosort = 1;
        }
        for (NSMenuItem *item in self.autosortPlaylistItem.submenu.itemArray) {
            item.state = item.tag == autosort ? NSControlStateValueOn : NSControlStateValueOff;
        }
    }
}

- (void)addNewPlaylist:(id)sender {
    int playlist = cocoaui_add_new_playlist ();
    if (playlist != -1) {
        deadbeef->plt_set_curr_idx (playlist);
    }
}

- (void)closePlaylist:(id)sender {
    [PlaylistCommands.sharedInstance removePlaylist:self.playlist window:self.parentView.window completion:self.playlistRemoved];
}

- (void)renamePlaylistAction:(NSMenuItem *)sender {
    NSRect rect = NSMakeRect(self.clickPoint.x, self.clickPoint.y, 1, 1);
    [PlaylistCommands.sharedInstance renamePlaylist:self.playlist relativeToRect:rect ofView:self.parentView preferredEdge:NSRectEdgeMaxY completion:self.playlistRenamed];
}

- (void)autosortAction:(NSMenuItem *)sender {
    if (self.playlist == NULL) {
        return;
    }
    deadbeef->plt_set_meta_int (self.playlist, "autosort_enabled", (int)sender.tag);
    deadbeef->plt_modified (self.playlist);
    [self updateAutosort];
}

@end
