//
//  TrackContextMenu.m
//  DeaDBeeF
//
//  Created by Oleksiy Yakovenko on 7/27/20.
//  Copyright © 2020 Oleksiy Yakovenko. All rights reserved.
//

#include <deadbeef/deadbeef.h>
#include "fileuri.h"
#include "artwork.h"
#import "DdbShared.h"
#import "Localization.h"
#import "NSMenu+ActionItems.h"
#import "PluginActionMenuItem.h"
#import "TrackCommands.h"
#import "TrackContextMenu.h"

extern DB_functions_t *deadbeef;

@interface TrackContextMenu()<NSMenuDelegate>

@property (nonatomic,weak) NSView *view; // the view to associate with this menu

@property (nonatomic) ddb_playlist_t *playlist;

@property (nonatomic) NSMenuItem *reloadMetadataItem;
@property (nonatomic) NSMenuItem *rgMenuItem;
@property (nonatomic) NSMenuItem *addToFrontOfQueueItem;
@property (nonatomic) NSMenuItem *addToQueueItem;
@property (nonatomic) NSMenuItem *removeFromQueueItem;
@property (nonatomic) NSMenuItem *removeFromPlaylistItem;
@property (nonatomic) NSMenuItem *convertItem;

@property (nonatomic) NSMenuItem *rgScanPerFileIfNotScannedItem;
@property (nonatomic) NSMenuItem *rgScanPerFileItem;
@property (nonatomic) NSMenuItem *rgScanAsSingleAlbumItem;
@property (nonatomic) NSMenuItem *rgScanAsAlbumsItem;
@property (nonatomic) NSMenuItem *rgRemoveInformationItem;

@property (nonatomic) NSMenuItem *showInFinderItem;
@property (nonatomic) NSMenuItem *deleteFromDiskItem;

@property (nonatomic) NSMenuItem *pluginActionsSeparatorItem;

@property (nonatomic) NSMenuItem *trackPropertiesItem;

@property (nonatomic) TrackList *selectedTracksList;

@end

@implementation TrackContextMenu

- (instancetype)initWithTitle:(NSString *)title {
    self = [self initWithView:[NSView new]];
    return nil;
}

- (instancetype)initWithCoder:(NSCoder *)coder {
    self = [self initWithView:[NSView new]];
    return nil;
}

- (instancetype)initWithView:(NSView *)view {
    self = [super initWithTitle:@""];
    self.view = view;
    self.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];

    // A bit of a hack: we can't control view/menu lifecycle,
    // but here we hold references to some low level objects which we'd like to cleanup before quitting.
    [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(applicationWillQuit:) name:@"ApplicationWillQuit" object:nil];

    return self;
}

- (void)applicationWillQuit:(NSNotification *)notification {
    [self cleanup];
}

- (void)dealloc {
    [self cleanup];
    [NSNotificationCenter.defaultCenter removeObserver:self];
}

- (void)cleanup {
    _selectedTracksList = nil;

    if (_playlist) {
        deadbeef->plt_unref (_playlist);
        _playlist = NULL;
    }
}

- (void)updateMenuItems {
    self.deleteFromDiskItem.hidden = deadbeef->conf_get_int("cocoaui.hide_remove_from_disk", 0);
}

- (void)update:(ddb_playlist_t *)playlist actionContext:(ddb_action_context_t)actionContext {
    [self update:playlist actionContext:actionContext isMediaLib:NO];
}

- (void)update:(ddb_playlist_t *)playlist actionContext:(ddb_action_context_t)actionContext isMediaLib:(BOOL)isMediaLib {
    [self removeAllItems];

    if (actionContext == DDB_ACTION_CTX_PLAYLIST && playlist == NULL) {
        [self cleanup]; // the menu may have been used for another playlist before
        return;
    }

    if (actionContext == DDB_ACTION_CTX_PLAYLIST) {
        self.selectedTracksList = [[TrackList alloc] initWithPlaylist:playlist context:actionContext];
    }

    self.reloadMetadataItem = [self insertItemWithTitle:_(@"Reload Metadata") action:@selector(reloadMetadata) keyEquivalent:@"" atIndex:0];
    self.reloadMetadataItem.target = self;

    NSMenu *rgMenu = [[NSMenu alloc] initWithTitle:_(@"ReplayGain")];
    rgMenu.font = [NSFont systemFontOfSize:NSFont.smallSystemFontSize];

    rgMenu.autoenablesItems = NO;

    self.rgScanPerFileIfNotScannedItem = [rgMenu addItemWithTitle:_(@"Scan Per-File Track Gain If Not Scanned") action:@selector(rgScanTracksIfNotScanned:) keyEquivalent:@""];
    self.rgScanPerFileIfNotScannedItem.target = self;
    self.rgScanPerFileItem = [rgMenu addItemWithTitle:_(@"Scan Per-File Track Gain") action:@selector(rgScanTracks:) keyEquivalent:@""];
    self.rgScanPerFileItem.target = self;
    self.rgScanAsSingleAlbumItem = [rgMenu addItemWithTitle:_(@"Scan Selection as Single Album") action:@selector(rgScanAlbum:) keyEquivalent:@""];
    self.rgScanAsSingleAlbumItem.target = self;
    self.rgScanAsAlbumsItem = [rgMenu addItemWithTitle:_(@"Scan Selection as Albums (By Tags)") action:@selector(rgScanAlbumsAuto:) keyEquivalent:@""];
    self.rgScanAsAlbumsItem.target = self;
    self.rgRemoveInformationItem = [rgMenu addItemWithTitle:_(@"Remove ReplayGain Information") action:@selector(rgRemove:) keyEquivalent:@""];
    self.rgRemoveInformationItem.target = self;

    self.rgMenuItem = [[NSMenuItem alloc] initWithTitle:_(@"ReplayGain") action:nil keyEquivalent:@""];
    self.rgMenuItem.submenu = rgMenu;
    [self addItem:self.rgMenuItem];

    if (!isMediaLib) {
        self.addToFrontOfQueueItem = [self addItemWithTitle:_(@"Play Next") action:@selector(addToFrontOfPlaybackQueue) keyEquivalent:@""];
        self.addToFrontOfQueueItem.target = self;

        self.addToQueueItem = [self addItemWithTitle:_(@"Play Later") action:@selector(addToPlaybackQueue) keyEquivalent:@""];
        self.addToQueueItem.target = self;

        self.removeFromQueueItem = [self addItemWithTitle:_(@"Remove from Playback Queue") action:@selector(removeFromPlaybackQueue) keyEquivalent:@""];
        self.removeFromQueueItem.target = self;

        self.removeFromPlaylistItem = [self addItemWithTitle:_(@"Remove From Playlist") action:@selector(delete:) keyEquivalent:DdbDeleteKeyEquivalent];
        self.removeFromPlaylistItem.target = self;
        self.removeFromPlaylistItem.keyEquivalentModifierMask = 0;
    }

    [self addItem:NSMenuItem.separatorItem];

    self.convertItem = [self addItemWithTitle:_(@"Convert") action:@selector(convertSelection) keyEquivalent:@""];
    self.convertItem.target = self;

    NSString *showInFinderTitle = [NSString stringWithFormat:_(@"Show in %@"), _(DdbFileManagerName)];
    self.showInFinderItem = [self addItemWithTitle:showInFinderTitle action:@selector(showInFinder) keyEquivalent:@""];
    self.showInFinderItem.target = self;
    self.deleteFromDiskItem = [self addItemWithTitle:_(@"Delete from Disk") action:@selector(deleteFromDisk) keyEquivalent:@""];
    self.deleteFromDiskItem.target = self;

    [self addItem:NSMenuItem.separatorItem];

    int selected_count = self.selectedTracksList.count;
    ddb_playItem_t **tracks = self.selectedTracksList.tracks;

    DB_playItem_t *selected = NULL;

    if (selected_count > 0) {
        selected = tracks[0];
    }

    self.showInFinderItem.enabled = selected_count != 0;
    self.deleteFromDiskItem.enabled = selected_count != 0;

    if ([self addPluginActionItemsForSelectedTrack:selected selectedCount:selected_count actionContext:actionContext]) {
        [self addItem:NSMenuItem.separatorItem];
    }

    self.trackPropertiesItem = [self addItemWithTitle:_(@"Track Properties") action:@selector(trackProperties) keyEquivalent:@""];
    self.trackPropertiesItem.target = self;

    self.autoenablesItems = NO;

    [self updateMenuItems];
    if (self.playlist != NULL){
        deadbeef->plt_unref (self.playlist);
    }
    self.playlist = playlist;
    if (playlist) {
        deadbeef->plt_ref (playlist);
    }
    BOOL enabled = selected_count != 0;
    self.reloadMetadataItem.enabled = enabled;
    self.reloadMetadataItem.target = self;
    BOOL has_rg_info = NO;
    BOOL can_be_rg_scanned = NO;
    if (enabled) {
        [self menuRGState:&can_be_rg_scanned hasRGInfo:&has_rg_info];
    }
    self.rgMenuItem.enabled = enabled;

    self.rgScanPerFileIfNotScannedItem.enabled = can_be_rg_scanned;
    self.rgScanPerFileItem.enabled = can_be_rg_scanned;
    self.rgScanAsSingleAlbumItem.enabled = can_be_rg_scanned;
    self.rgScanAsAlbumsItem.enabled = can_be_rg_scanned;
    self.rgRemoveInformationItem.enabled = has_rg_info;

    self.addToFrontOfQueueItem.enabled = enabled;
    self.addToQueueItem.enabled = enabled;
    self.removeFromQueueItem.enabled = enabled;
    self.removeFromPlaylistItem.enabled = enabled;
    self.convertItem.enabled = enabled;
    self.trackPropertiesItem.enabled = enabled;
    self.trackPropertiesItem.target = self;
}

- (void)updateWithTrackList:(ddb_playItem_t **)tracks count:(NSUInteger)count playlist:(ddb_playlist_t *)plt currentTrack:(ddb_playItem_t *)currentTrack currentTrackIdx:(int)currentTrackIdx {
    [self updateMenuItems];
    self.selectedTracksList = nil;
    if (tracks != NULL) {
        self.selectedTracksList = [[TrackList alloc] initWithTracks:tracks count:(int)count playlist:plt context:DDB_ACTION_CTX_SELECTION currentTrack:currentTrack currentTrackIdx:currentTrackIdx];
    }
}

- (void)menuRGState:(BOOL *)canBeRGScanned hasRGInfo:(BOOL *)hasRGInfo {
    BOOL __block has_rg_info = NO;
    BOOL __block can_be_rg_scanned = NO;

    [self forEachTrack:^(DB_playItem_t *it){
        if (deadbeef->is_local_file (deadbeef->pl_find_meta (it, ":URI"))) {
            if (DdbReplayGainCanScanTrack (it)) {
                can_be_rg_scanned = YES;
            }
            if (DdbReplayGainFilterPassesTrack (DdbReplayGainTrackFilterWithGain, it)) {
                has_rg_info = YES;
                return NO;
            }
        }
        return YES;
    }];

    *canBeRGScanned = can_be_rg_scanned;
    *hasRGInfo = has_rg_info;
}

- (void)reloadMetadata {
    [self forEachTrack:^BOOL(DB_playItem_t *it) {
        char decoder_id[100];
        const char *dec = deadbeef->pl_find_meta (it, ":DECODER");
        if (dec) {
            strncpy (decoder_id, dec, sizeof (decoder_id));
        }
        int match = deadbeef->is_local_file (deadbeef->pl_find_meta (it, ":URI")) && dec;

        if (match) {
            uint32_t f = deadbeef->pl_get_item_flags (it);
            if (!(f & DDB_IS_SUBTRACK)) {
                f &= ~DDB_TAG_MASK;
                deadbeef->pl_set_item_flags (it, f);
                DB_decoder_t **decoders = deadbeef->plug_get_decoder_list ();
                for (int i = 0; decoders[i]; i++) {
                    if (!strcmp (decoders[i]->plugin.id, decoder_id)) {
                        if (decoders[i]->read_metadata) {
                            decoders[i]->read_metadata (it);
                        }
                        break;
                    }
                }
            }
        }
        return YES;
    }];

    if (self.selectedTracksList.playlist != NULL) {
        deadbeef->plt_modified (self.selectedTracksList.playlist);
    }

    [((id<TrackContextMenuDelegate>)self.delegate) trackContextMenuDidReloadMetadata:self];
}

#pragma mark -

- (void)rgRemove:(id)sender {
    [TrackCommands.sharedInstance removeReplayGainOfTracks:self.selectedTracksList];
}

- (void)rgScanAlbum:(id)sender {
    [self rgScan:DDB_RG_SCAN_MODE_SINGLE_ALBUM filter:DdbReplayGainTrackFilterAll];
}

- (void)rgScanAlbumsAuto:(id)sender {
    [self rgScan:DDB_RG_SCAN_MODE_ALBUMS_FROM_TAGS filter:DdbReplayGainTrackFilterAll];
}

- (void)rgScanTracksIfNotScanned:(id)sender {
    [self rgScan:DDB_RG_SCAN_MODE_TRACK filter:DdbReplayGainTrackFilterWithoutTrackGain];
}

- (void)rgScanTracks:(id)sender {
    [self rgScan:DDB_RG_SCAN_MODE_TRACK filter:DdbReplayGainTrackFilterAll];
}

- (void)rgScan:(ddb_rg_scan_mode_t)mode filter:(DdbReplayGainTrackFilter)filter {
    [TrackCommands.sharedInstance scanReplayGainOfTracks:self.selectedTracksList mode:mode filter:filter];
}

- (void)forEachTrack:(BOOL (^)(DB_playItem_t *it))block {
    ddb_playItem_t **tracks = self.selectedTracksList.tracks;
    int count = self.selectedTracksList.count;

    for (int i = 0; i < count; i++) {
        BOOL res = block (tracks[i]);
        if (!res) {
            return;
        }
    }
}

#pragma mark -

- (void)convertSelection {
    [TrackCommands.sharedInstance convertTracks:self.selectedTracksList];
}

- (void)deleteFromDisk {
    [TrackCommands.sharedInstance deleteFilesOfTracks:self.selectedTracksList window:self.view.window completion:^(BOOL cancelled) {
        [((id<TrackContextMenuDelegate>)self.delegate) trackContextMenuDidDeleteFiles:self cancelled:cancelled];
    }];
}

- (NSArray<NSURL *> *)fileURLs {
    NSMutableArray<NSURL *> *urls = [NSMutableArray arrayWithCapacity:self.selectedTracksList.count];
    [self forEachTrack:^(DB_playItem_t *it) {
        if (deadbeef->pl_is_selected (it)) {
            const char *uri = deadbeef->pl_find_meta (it, ":URI");
            const char *path = ddb_file_uri_path (uri);
            NSURL *url = path ? [NSURL fileURLWithPath:@(path)] : nil;
            if (url) {
                [urls addObject:url];
            }
        }
        return YES;
    }];
    return urls;
}

- (void)showInFinder {
    NSArray<NSURL *> *urls = [self fileURLs];
    if (urls.count > 0) {
        [NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:urls];
    }
}

#pragma mark - Playback Queue

- (void)addToFrontOfPlaybackQueue {
    __block int n = 0;
    [self forEachTrack:^BOOL(DB_playItem_t *it) {
        deadbeef->playqueue_insert_at (n++, it);
        return YES;
    }];
}

- (void)addToPlaybackQueue {
    [self forEachTrack:^BOOL(DB_playItem_t *it) {
        deadbeef->playqueue_push (it);
        return YES;
    }];
}

- (void)removeFromPlaybackQueue {
    [self forEachTrack:^BOOL(DB_playItem_t *it) {
        deadbeef->playqueue_remove (it);
        return YES;
    }];
}

- (void)trackProperties {
    [((id<TrackContextMenuDelegate>)self.delegate) trackContextMenuShowTrackProperties:self];
}

- (void)delete:(id)sender {
    [self forEachTrack:^BOOL(DB_playItem_t *it) {
        deadbeef->plt_remove_item(self.playlist, it);
        return YES;
    }];
    deadbeef->sendmessage(DB_EV_PLAYLISTCHANGED, 0, DDB_PLAYLIST_CHANGE_CONTENT, 0);
}

@end
