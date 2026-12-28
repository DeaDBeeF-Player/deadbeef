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

#import <XCTest/XCTest.h>
#import "PlaylistBrowserViewController.h"
#import "PlaylistContextMenu.h"
#import "TrackCommands.h"
#import "TrackContextMenu.h"
#import "TrackPropertiesWindowController.h"
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"
#include "plmeta.h"
#include "pltmeta.h"
#include "plugins.h"

extern DB_functions_t *deadbeef;

static NSMutableArray<NSString *> *_commands;
static NSMutableArray<NSString *> *_reloaded;

static NSString *
_name_of_track (ddb_playItem_t *track) {
    return @(pl_find_meta ((playItem_t *)track, ":URI")).lastPathComponent;
}

/// Takes the place of the real class, which is not in the tests: nothing is scanned, converted, deleted or shown.
@implementation TrackCommands

+ (TrackCommands *)sharedInstance {
    static TrackCommands *instance;
    static dispatch_once_t onceToken;
    dispatch_once (&onceToken, ^{
        instance = [TrackCommands new];
    });
    return instance;
}

- (void)addCommand:(NSString *)command tracks:(TrackList *)tracks {
    NSMutableArray<NSString *> *names = [NSMutableArray new];
    for (int i = 0; i < tracks.count; i++) {
        [names addObject:_name_of_track (tracks.tracks[i])];
    }
    [_commands addObject:[NSString stringWithFormat:@"%@: %@", command, [names componentsJoinedByString:@" "]]];
}

- (void)scanReplayGainOfTracks:(TrackList *)tracks mode:(ddb_rg_scan_mode_t)mode filter:(DdbReplayGainTrackFilter)filter {
    [self addCommand:@"scan" tracks:tracks];
}

- (void)removeReplayGainOfTracks:(TrackList *)tracks {
    [self addCommand:@"remove gain" tracks:tracks];
}

- (void)convertTracks:(TrackList *)tracks {
    [self addCommand:@"convert" tracks:tracks];
}

- (void)deleteFilesOfTracks:(TrackList *)tracks window:(NSWindow *)window completion:(void (^)(BOOL cancelled))completion {
    [self addCommand:@"delete" tracks:tracks];
}

- (void)showFilesOfTracks:(TrackList *)tracks window:(NSWindow *)window {
    [self addCommand:@"show" tracks:tracks];
}

@end

static BOOL _filesCanBeRead;

/// Removes the tags, as the real plugins do, also when it fails after that
static int
_read_metadata (ddb_playItem_t *track) {
    [_reloaded addObject:_name_of_track (track)];
    deadbeef->pl_delete_all_meta (track);
    return _filesCanBeRead ? 0 : -1;
}

static DB_decoder_t _decoder = {
    .plugin.id = "menu_test_decoder",
    .read_metadata = _read_metadata,
};

static DB_decoder_t *_decoders[] = { &_decoder, NULL };

static DB_decoder_t **
_get_decoder_list (void) {
    return _decoders;
}

/// The real class needs all of the window
@implementation TrackPropertiesWindowController

- (void)setPlaylist:(ddb_playlist_t *)playlist context:(ddb_action_context_t)context {
}

- (void)setMediaLibraryItems:(NSArray<MediaLibraryItem *> *)mediaLibraryItems {
}

@end

static ddb_playlist_t *_browserPlaylist;
static int _addedPlaylists;

static ddb_playlist_t *
_get_playlist_for_idx (int idx) {
    if (idx != 0) {
        return NULL;
    }
    plt_ref ((playlist_t *)_browserPlaylist);
    return _browserPlaylist;
}

static int
_add_playlist (int before, const char *title) {
    _addedPlaylists++;
    return -1;
}

@interface ClickedTableView : NSTableView
@property (nonatomic) NSInteger testClickedRow;
@end

@implementation ClickedTableView

- (NSInteger)clickedRow {
    return self.testClickedRow;
}

@end

@interface PlaylistBrowserViewController (Tests)
- (void)menuNeedsUpdate:(NSMenu *)menu;
@end

/// Tests which tracks the commands of the context menus work on: those of a playlist take all its tracks, those of tracks
/// take the selected ones.
@interface TrackContextMenuTests : XCTestCase

@property (nonatomic) playlist_t *current;
@property (nonatomic) playlist_t *other;
@property (nonatomic) NSView *view;

@end

@implementation TrackContextMenuTests {
    DB_functions_t *_savedApi;
    DB_functions_t _api;
}

- (void)setUp {
    conf_init (); // plt_set_curr uses the settings
    conf_enable_saving (0);
    messagepump_init ();
    _savedApi = deadbeef;
    _api = *deadbeef;
    _api.plug_get_decoder_list = _get_decoder_list;
    deadbeef = &_api;
    _commands = [NSMutableArray new];
    _reloaded = [NSMutableArray new];
    _filesCanBeRead = YES;
    self.current = [self playlistWithName:@"current" selected:1];
    self.other = [self playlistWithName:@"other" selected:0];
    plt_set_curr (self.current);
    self.view = [NSView new];
}

- (void)tearDown {
    action_set_playlist (NULL);
    plt_set_curr (NULL);
    plt_unref (self.current);
    plt_unref (self.other);
    deadbeef = _savedApi;
    messagepump_free ();
    conf_free ();
}

/// Three tracks, the last one has a gain
- (playlist_t *)playlistWithName:(NSString *)name selected:(int)selectedCount {
    playlist_t *plt = plt_alloc ("Test"); // (not in the list of the playlists, which is saved to disk)
    for (int i = 0; i < 3; i++) {
        NSString *path = [NSString stringWithFormat:@"/nonexistent-deadbeef-test/%@%d", name, i];
        playItem_t *it = pl_item_alloc_init (path.UTF8String, "menu_test_decoder");
        plt_insert_item (plt, plt->tail[PL_MAIN], it);
        plt_set_item_duration (plt, it, 10);
        pl_set_selected_in_playlist (plt, it, i < selectedCount);
        if (i == 2) {
            pl_replace_meta (it, ":REPLAYGAIN_TRACKGAIN", "-6.50 dB");
        }
        pl_item_unref (it);
    }
    return plt;
}

- (PlaylistContextMenu *)menuOfPlaylist:(playlist_t *)plt {
    PlaylistContextMenu *menu = [[PlaylistContextMenu alloc] initWithView:self.view];
    [menu updateWithPlaylist:(ddb_playlist_t *)plt];
    return menu;
}

/// The menu for the selected track of the current playlist
- (TrackContextMenu *)menuOfTracks {
    TrackContextMenu *menu = [[TrackContextMenu alloc] initWithView:self.view];
    ddb_playItem_t *track = (ddb_playItem_t *)self.current->head[PL_MAIN];
    ddb_playlist_t *plt = (ddb_playlist_t *)self.current;
    [menu updateWithTrackList:&track count:1 playlist:plt currentTrack:NULL currentTrackIdx:-1];
    [menu update:plt actionContext:DDB_ACTION_CTX_SELECTION];
    return menu;
}

- (void)choose:(NSString *)itemName in:(NSMenu *)menu {
    NSMenuItem *item = [menu valueForKey:itemName];
    XCTAssertTrue(item.enabled, @"%@", itemName);
    XCTAssertTrue([NSApplication.sharedApplication sendAction:item.action to:item.target from:item], @"%@", itemName);
}

- (BOOL)isEnabled:(NSString *)itemName in:(NSMenu *)menu {
    return ((NSMenuItem *)[menu valueForKey:itemName]).enabled;
}

#pragma mark - The menu of a playlist

- (void)test_playlist_nothingSelected_replayGainWorksOnAllTracks {
    PlaylistContextMenu *menu = [self menuOfPlaylist:self.other];
    for (NSString *name in @[@"rgScanPerFileIfNotScannedItem", @"rgScanPerFileItem", @"rgScanAsSingleAlbumItem", @"rgScanAsAlbumsItem"]) {
        [_commands removeAllObjects];
        [self choose:name in:menu];
        XCTAssertEqualObjects(_commands, @[@"scan: other0 other1 other2"], @"%@", name);
    }
    [_commands removeAllObjects];
    [self choose:@"rgRemoveInformationItem" in:menu];
    XCTAssertEqualObjects(_commands, @[@"remove gain: other0 other1 other2"]);
}

- (void)test_playlist_gainOnlyInTrackWhichIsNotSelected_removeIsEnabled {
    XCTAssertTrue([self isEnabled:@"rgRemoveInformationItem" in:[self menuOfPlaylist:self.current]]);
}

- (void)test_playlist_reloadMetadata_readsAllTracks {
    int modification = plt_get_modification_idx (self.other);
    [self choose:@"reloadMetadataItem" in:[self menuOfPlaylist:self.other]];
    XCTAssertEqualObjects(_reloaded, (@[@"other0", @"other1", @"other2"]));
    XCTAssertNotEqual(plt_get_modification_idx (self.other), modification, @"otherwise it is not saved");
}

- (void)test_playlist_oneSelected_reloadMetadataReadsAllTracks {
    [self choose:@"reloadMetadataItem" in:[self menuOfPlaylist:self.current]];
    XCTAssertEqualObjects(_reloaded, (@[@"current0", @"current1", @"current2"]));
}

- (void)test_playlist_reloadMetadata_tagsAreKeptOnlyIfFileCantBeRead {
    playItem_t *it = self.other->head[PL_MAIN];
    pl_add_meta (it, "title", "Title");
    _filesCanBeRead = NO;
    [self choose:@"reloadMetadataItem" in:[self menuOfPlaylist:self.other]];
    XCTAssertEqual(_reloaded.count, 3);
    XCTAssertEqualObjects(@(pl_find_meta (it, "title") ?: ""), @"Title");

    _filesCanBeRead = YES;
    [self choose:@"reloadMetadataItem" in:[self menuOfPlaylist:self.other]];
    XCTAssertTrue(pl_find_meta (it, "title") == NULL);
}

- (void)test_playlist_showInFileManager_getsAllTracks {
    [self choose:@"showInFinderItem" in:[self menuOfPlaylist:self.current]];
    [self choose:@"showInFinderItem" in:[self menuOfPlaylist:self.other]];
    XCTAssertEqualObjects(_commands, (@[@"show: current0 current1 current2", @"show: other0 other1 other2"]));
}

- (void)test_playlist_convertAndDelete_getAllTracks {
    PlaylistContextMenu *menu = [self menuOfPlaylist:self.other];
    [self choose:@"convertItem" in:menu];
    [self choose:@"deleteFromDiskItem" in:menu];
    XCTAssertEqualObjects(_commands, (@[@"convert: other0 other1 other2", @"delete: other0 other1 other2"]));
}

/// The items of the Autosort submenu, the chosen ones with a mark: off, entire playlist, only new tracks
- (NSString *)autosortStatesOf:(PlaylistContextMenu *)menu {
    NSMenuItem *autosort = [menu valueForKey:@"autosortPlaylistItem"];
    NSMutableString *states = [NSMutableString new];
    for (NSMenuItem *item in autosort.submenu.itemArray) {
        [states appendString:item.state == NSControlStateValueOn ? @"x" : @"-"];
    }
    return states;
}

- (void)test_playlist_autosort_theChosenWayIsMarked {
    XCTAssertEqualObjects([self autosortStatesOf:[self menuOfPlaylist:self.other]], @"x--", @"not set");
    NSArray<NSString *> *expected = @[@"x--", @"-x-", @"--x"];
    for (int i = 0; i < 3; i++) {
        plt_set_meta_int (self.other, "autosort_enabled", i);
        XCTAssertEqualObjects([self autosortStatesOf:[self menuOfPlaylist:self.other]], expected[i]);
    }
}

/// A tooltip of the item with the submenu would cover the submenu
- (void)test_playlist_autosort_onlyTheTwoWaysHaveATooltip {
    NSMenuItem *autosort = [[self menuOfPlaylist:self.other] valueForKey:@"autosortPlaylistItem"];
    XCTAssertNil(autosort.toolTip);
    NSMutableArray<NSNumber *> *tooltips = [NSMutableArray new];
    for (NSMenuItem *item in autosort.submenu.itemArray) {
        [tooltips addObject:@(item.toolTip.length > 0)];
    }
    XCTAssertEqualObjects(tooltips, (@[@NO, @YES, @YES]));
}

- (void)test_playlist_autosort_theWayIsSavedInThePlaylist {
    NSArray<NSString *> *expected = @[@"x--", @"-x-", @"--x"];
    for (NSNumber *way in @[@2, @1, @0]) {
        PlaylistContextMenu *menu = [self menuOfPlaylist:self.other];
        NSMenu *submenu = ((NSMenuItem *)[menu valueForKey:@"autosortPlaylistItem"]).submenu;
        XCTAssertEqual(submenu.numberOfItems, 3);
        if (submenu.numberOfItems != 3) {
            return;
        }
        int modification = plt_get_modification_idx (self.other);
        NSMenuItem *item = submenu.itemArray[way.intValue];
        XCTAssertTrue([NSApplication.sharedApplication sendAction:item.action to:item.target from:item]);
        XCTAssertEqual(plt_find_meta_int (self.other, "autosort_enabled", -1), way.intValue);
        XCTAssertEqualObjects([self autosortStatesOf:menu], expected[way.intValue]);
        XCTAssertNotEqual(plt_get_modification_idx (self.other), modification, @"otherwise it is not saved");
    }
    XCTAssertEqual(plt_find_meta_int (self.current, "autosort_enabled", -1), -1, @"the other playlist");
}

#pragma mark - The menu without a playlist

/// Only "Add New Playlist" is there, and nothing of the playlist which was clicked before
- (void)checkMenuWithoutPlaylist:(PlaylistContextMenu *)menu {
    XCTAssertEqual(menu.numberOfItems, 1);
    XCTAssertEqualObjects(NSStringFromSelector (menu.itemArray.firstObject.action), @"addNewPlaylist:");
    XCTAssertEqual(((TrackList *)[menu valueForKey:@"selectedTracksList"]).count, 0);
}

- (void)test_noPlaylist_afterAPlaylist_onlyAddNewPlaylistIsLeft {
    int refc = self.other->refc;
    @autoreleasepool {
        PlaylistContextMenu *menu = [self menuOfPlaylist:self.other];
        XCTAssertGreaterThan(menu.numberOfItems, 10);
        [menu updateWithPlaylist:NULL];
        [self checkMenuWithoutPlaylist:menu];
    }
    XCTAssertEqual(self.other->refc, refc);
}

- (void)test_playlistBrowser_clickInTheEmptyArea_onlyAddNewPlaylistIsLeft {
    _browserPlaylist = (ddb_playlist_t *)self.other;
    _addedPlaylists = 0;
    _api.plt_get_for_idx = _get_playlist_for_idx;
    _api.plt_add2 = _add_playlist;

    PlaylistBrowserViewController *controller = [PlaylistBrowserViewController new];
    ClickedTableView *tableView = [ClickedTableView new];
    PlaylistContextMenu *menu = [[PlaylistContextMenu alloc] initWithView:self.view];
    tableView.menu = menu;
    [controller setValue:tableView forKey:@"tableView"];

    tableView.testClickedRow = 0;
    [controller menuNeedsUpdate:menu];
    XCTAssertEqual(((TrackList *)[menu valueForKey:@"selectedTracksList"]).count, 3);

    tableView.testClickedRow = -1;
    [controller menuNeedsUpdate:menu];
    [self checkMenuWithoutPlaylist:menu];
    ddb_playlist_t *actionPlaylist = deadbeef->action_get_playlist ();
    XCTAssertEqual(actionPlaylist, (ddb_playlist_t *)self.current, @"no playlist is set for the actions, so it is the current one");
    deadbeef->plt_unref (actionPlaylist);

    NSMenuItem *item = menu.itemArray.firstObject;
    [NSApplication.sharedApplication sendAction:item.action to:item.target from:item];
    XCTAssertEqual(_addedPlaylists, 1);
}

#pragma mark - The menu of tracks

- (void)test_tracks_commandsWorkOnTheSelection {
    TrackContextMenu *menu = [self menuOfTracks];
    [self choose:@"rgScanPerFileItem" in:menu];
    [self choose:@"convertItem" in:menu];
    [self choose:@"deleteFromDiskItem" in:menu];
    [self choose:@"showInFinderItem" in:menu];
    [self choose:@"reloadMetadataItem" in:menu];
    XCTAssertEqualObjects(_commands, (@[@"scan: current0", @"convert: current0", @"delete: current0", @"show: current0"]));
    XCTAssertEqualObjects(_reloaded, @[@"current0"]);
}

- (void)test_tracks_gainOnlyInTrackWhichIsNotSelected_removeIsDisabled {
    XCTAssertFalse([self isEnabled:@"rgRemoveInformationItem" in:[self menuOfTracks]]);
}

@end
