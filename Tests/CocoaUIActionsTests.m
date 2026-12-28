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
#import "CocoaUIActions.h"
#include "conf.h"
#include "messagepump.h"
#include "playlist.h"
#include "plugins.h"

extern DB_functions_t *deadbeef;

static playItem_t *_playingTrack;

static ddb_playItem_t *
_get_playing_track (void) {
    if (_playingTrack != NULL) {
        pl_item_ref (_playingTrack);
    }
    return (ddb_playItem_t *)_playingTrack;
}

static ddb_repeat_t _repeatMode;
static ddb_shuffle_t _shuffleMode;

static ddb_repeat_t
_get_repeat (void) {
    return _repeatMode;
}

static void
_set_repeat (ddb_repeat_t mode) {
    _repeatMode = mode;
}

static ddb_shuffle_t
_get_shuffle (void) {
    return _shuffleMode;
}

static void
_set_shuffle (ddb_shuffle_t mode) {
    _shuffleMode = mode;
}

/// Writes down what the actions ask for
@interface TestActionPerformer : NSObject <CocoaUIActionPerformer>

@property (nonatomic) NSMutableArray<NSString *> *calls;
@property (nonatomic) NSMutableArray<TrackList *> *trackLists;

@end

@implementation TestActionPerformer

- (instancetype)init {
    self = [super init];
    if (self != nil) {
        _calls = [NSMutableArray new];
        _trackLists = [NSMutableArray new];
    }
    return self;
}

- (void)addCall:(NSString *)call tracks:(TrackList *)tracks {
    XCTAssertTrue(NSThread.isMainThread);
    [self.calls addObject:call];
    [self.trackLists addObject:tracks];
}

- (void)scanReplayGainOfTracks:(TrackList *)tracks mode:(ddb_rg_scan_mode_t)mode filter:(DdbReplayGainTrackFilter)filter {
    [self addCall:[NSString stringWithFormat:@"scan mode %d filter %d", (int)mode, (int)filter] tracks:tracks];
}

- (void)removeReplayGainOfTracks:(TrackList *)tracks {
    [self addCall:@"remove replaygain" tracks:tracks];
}

- (void)convertTracks:(TrackList *)tracks {
    [self addCall:@"convert" tracks:tracks];
}

- (void)deleteFilesOfTracks:(TrackList *)tracks {
    [self addCall:[NSString stringWithFormat:@"delete, context %d", (int)tracks.context] tracks:tracks];
}

- (void)addCall:(NSString *)call {
    XCTAssertTrue(NSThread.isMainThread);
    [self.calls addObject:call];
}

- (void)refreshMediaLibrary {
    [self addCall:@"refresh"];
}

- (void)addCall:(NSString *)call playlist:(ddb_playlist_t *)playlist {
    [self addCall:[NSString stringWithFormat:@"%@ %s", call, ((playlist_t *)playlist)->title]];
}

- (void)cropPlaylistToSelection:(ddb_playlist_t *)playlist {
    [self addCall:@"crop" playlist:playlist];
}

- (void)removePlaylist:(ddb_playlist_t *)playlist {
    [self addCall:@"remove" playlist:playlist];
}

- (void)renamePlaylist:(ddb_playlist_t *)playlist {
    [self addCall:@"rename" playlist:playlist];
}

- (void)setMainWindowVisible:(BOOL)visible {
    [self addCall:visible ? @"show main window" : @"hide main window"];
}

- (void)setEqualizerVisible:(BOOL)visible {
    [self addCall:visible ? @"show equalizer" : @"hide equalizer"];
}

- (void)toggleMenuBar {
    [self addCall:@"toggle menu bar"];
}

@end

/// Tests which tracks the actions of the plugin work on.
@interface CocoaUIActionsTests : XCTestCase

@property (nonatomic) playlist_t *current;
@property (nonatomic) playlist_t *other;
@property (nonatomic) TestActionPerformer *performer;

@end

@implementation CocoaUIActionsTests {
    DB_functions_t *_savedApi;
    DB_functions_t _api;
}

- (void)setUp {
    conf_init (); // plt_set_curr uses the settings
    conf_enable_saving (0);
    messagepump_init ();
    _savedApi = deadbeef;
    _api = *deadbeef;
    _api.streamer_get_playing_track_safe = _get_playing_track;
    _api.streamer_get_repeat = _get_repeat;
    _api.streamer_set_repeat = _set_repeat;
    _api.streamer_get_shuffle = _get_shuffle;
    _api.streamer_set_shuffle = _set_shuffle;
    deadbeef = &_api;
    self.current = [self playlistWithTracks:3 selected:2];
    self.other = [self playlistWithTracks:2 selected:0];
    plt_set_curr (self.current);
    self.performer = [TestActionPerformer new];
    CocoaUIActions.performer = self.performer;
}

- (void)tearDown {
    CocoaUIActions.performer = nil;
    self.performer = nil;
    _playingTrack = NULL;
    action_set_playlist (NULL);
    plt_set_curr (NULL);
    plt_unref (self.current);
    plt_unref (self.other);
    deadbeef = _savedApi;
    messagepump_free ();
    conf_free ();
}

- (playlist_t *)playlistWithTracks:(int)count selected:(int)selectedCount {
    playlist_t *plt = plt_alloc ("Test"); // (not in the list of the playlists, which is saved to disk)
    for (int i = 0; i < count; i++) {
        playItem_t *it = pl_item_alloc_init ("/nonexistent-deadbeef-test/a.fake", "stdmpg");
        plt_insert_item (plt, plt->tail[PL_MAIN], it);
        pl_set_selected_in_playlist (plt, it, i < selectedCount);
        pl_item_unref (it);
    }
    return plt;
}

- (DB_plugin_action_t *)actionWithName:(NSString *)name {
    for (DB_plugin_action_t *action = CocoaUIGetActions (NULL); action != NULL; action = action->next) {
        if (!strcmp (action->name, name.UTF8String)) {
            return action;
        }
    }
    XCTFail(@"no action %@", name);
    return NULL;
}

- (void)waitForMainQueue {
    XCTestExpectation *done = [self expectationWithDescription:@"done"];
    dispatch_async (dispatch_get_main_queue (), ^{
        [done fulfill];
    });
    [self waitForExpectations:@[done] timeout:5];
}

/// Runs the action on another thread, as the command line does
- (void)runAction:(NSString *)name context:(ddb_action_context_t)context {
    DB_plugin_action_t *action = [self actionWithName:name];
    XCTestExpectation *done = [self expectationWithDescription:@"run"];
    dispatch_async (dispatch_get_global_queue (DISPATCH_QUEUE_PRIORITY_DEFAULT, 0), ^{
        action->callback2 (action, context);
        [done fulfill];
    });
    [self waitForExpectations:@[done] timeout:5];
    [self waitForMainQueue];
}

- (NSArray<NSValue *> *)valuesOf:(TrackList *)tracks {
    NSMutableArray<NSValue *> *values = [NSMutableArray new];
    for (int i = 0; i < tracks.count; i++) {
        [values addObject:[NSValue valueWithPointer:tracks.tracks[i]]];
    }
    return values;
}

- (NSArray<NSValue *> *)firstTracks:(int)count of:(playlist_t *)plt {
    NSMutableArray<NSValue *> *values = [NSMutableArray new];
    for (playItem_t *it = plt->head[PL_MAIN]; it != NULL && values.count < count; it = it->next[PL_MAIN]) {
        [values addObject:[NSValue valueWithPointer:it]];
    }
    return values;
}

#pragma mark - The list

- (void)test_actions_areNotForTheMenus {
    NSMutableSet<NSString *> *names = [NSMutableSet new];
    for (DB_plugin_action_t *action = CocoaUIGetActions (NULL); action != NULL; action = action->next) {
        XCTAssertEqual(action->flags & DB_ACTION_ADD_MENU, 0, @"%s", action->name);
        XCTAssertTrue(action->title != NULL && action->callback2 != NULL && action->callback == NULL, @"%s", action->name);
        XCTAssertFalse([names containsObject:@(action->name)], @"%s", action->name);
        [names addObject:@(action->name)];
    }
}

#pragma mark - The tracks

- (void)test_selection_getsTheSelectedTracks {
    [self runAction:@"rg_scan_perfile_track_gain" context:DDB_ACTION_CTX_SELECTION];
    XCTAssertEqualObjects(self.performer.calls, @[@"scan mode 1 filter 0"]);
    XCTAssertEqualObjects([self valuesOf:self.performer.trackLists.firstObject], [self firstTracks:2 of:self.current]);
    XCTAssertEqual(self.performer.trackLists.firstObject.playlist, (ddb_playlist_t *)self.current);
}

- (void)test_playlist_getsAllTracksOfThePlaylistOfTheAction {
    action_set_playlist ((ddb_playlist_t *)self.other);
    [self runAction:@"rg_remove_info" context:DDB_ACTION_CTX_PLAYLIST];
    XCTAssertEqualObjects(self.performer.calls, @[@"remove replaygain"]);
    XCTAssertEqualObjects([self valuesOf:self.performer.trackLists.firstObject], [self firstTracks:2 of:self.other]);
}

- (void)test_nowPlaying_getsThePlayingTrackOfAnotherPlaylist {
    _playingTrack = self.other->tail[PL_MAIN];
    [self runAction:@"rg_remove_info" context:DDB_ACTION_CTX_NOWPLAYING];
    TrackList *tracks = self.performer.trackLists.firstObject;
    XCTAssertEqualObjects([self valuesOf:tracks], @[[NSValue valueWithPointer:_playingTrack]]);
    XCTAssertEqual(tracks.context, DDB_ACTION_CTX_NOWPLAYING);
}

- (void)test_nowPlaying_nothingPlays_doesNothing {
    [self runAction:@"rg_remove_info" context:DDB_ACTION_CTX_NOWPLAYING];
    XCTAssertEqualObjects(self.performer.calls, @[]);
}

- (void)test_selection_nothingSelected_doesNothing {
    plt_set_curr (self.other);
    [self runAction:@"rg_scan_perfile_track_gain" context:DDB_ACTION_CTX_SELECTION];
    XCTAssertEqualObjects(self.performer.calls, @[]);
}

- (void)test_emptyPlaylist_doesNothing {
    playlist_t *empty = [self playlistWithTracks:0 selected:0];
    plt_set_curr (empty);
    [self runAction:@"rg_scan_perfile_track_gain" context:DDB_ACTION_CTX_SELECTION];
    [self runAction:@"rg_scan_perfile_track_gain" context:DDB_ACTION_CTX_PLAYLIST];
    XCTAssertEqualObjects(self.performer.calls, @[]);
    plt_set_curr (self.current);
    plt_unref (empty);
}

- (void)test_noPerformer_doesNothing {
    CocoaUIActions.performer = nil;
    [self runAction:@"rg_scan_perfile_track_gain" context:DDB_ACTION_CTX_SELECTION];
    XCTAssertEqualObjects(self.performer.calls, @[]);
}

- (void)test_references_areBalanced {
    playItem_t *first = self.current->head[PL_MAIN];
    _playingTrack = first;
    int refc = first->_refc;
    @autoreleasepool {
        [self runAction:@"rg_remove_info" context:DDB_ACTION_CTX_NOWPLAYING];
        [self runAction:@"rg_remove_info" context:DDB_ACTION_CTX_SELECTION];
        [self runAction:@"rg_remove_info" context:DDB_ACTION_CTX_PLAYLIST];
        XCTAssertEqual(self.performer.calls.count, 3);
        XCTAssertGreaterThan(first->_refc, refc, @"the tracks stay while they are needed");
        [self.performer.trackLists removeAllObjects];
    }
    [self waitForMainQueue];
    XCTAssertEqual(first->_refc, refc);
}

#pragma mark - ReplayGain

- (void)test_replayGain_modesAndFilters {
    for (NSString *name in @[@"rg_scan_perfile_track_gain", @"scan_all_tracks_without_Rg", @"rg_scan_selection_as_album", @"rg_scan_selection_as_albums"]) {
        [self runAction:name context:DDB_ACTION_CTX_SELECTION];
    }
    NSArray *calls = @[
        [NSString stringWithFormat:@"scan mode %d filter %d", DDB_RG_SCAN_MODE_TRACK, (int)DdbReplayGainTrackFilterAll],
        [NSString stringWithFormat:@"scan mode %d filter %d", DDB_RG_SCAN_MODE_TRACK, (int)DdbReplayGainTrackFilterWithoutTrackGain],
        [NSString stringWithFormat:@"scan mode %d filter %d", DDB_RG_SCAN_MODE_SINGLE_ALBUM, (int)DdbReplayGainTrackFilterAll],
        [NSString stringWithFormat:@"scan mode %d filter %d", DDB_RG_SCAN_MODE_ALBUMS_FROM_TAGS, (int)DdbReplayGainTrackFilterAll],
    ];
    XCTAssertEqualObjects(self.performer.calls, calls);
}

#pragma mark - Files

- (void)test_convert_getsTheTracks {
    [self runAction:@"convert" context:DDB_ACTION_CTX_SELECTION];
    XCTAssertEqualObjects(self.performer.calls, @[@"convert"]);
    XCTAssertEqualObjects([self valuesOf:self.performer.trackLists.firstObject], [self firstTracks:2 of:self.current]);
}

- (void)test_deleteFromDisk_getsTheTracksAndTheContextForTheQuestion {
    _playingTrack = self.current->tail[PL_MAIN];
    [self runAction:@"delete_from_disk" context:DDB_ACTION_CTX_SELECTION];
    [self runAction:@"delete_from_disk" context:DDB_ACTION_CTX_PLAYLIST];
    [self runAction:@"delete_from_disk" context:DDB_ACTION_CTX_NOWPLAYING];
    NSArray *calls = @[
        [NSString stringWithFormat:@"delete, context %d", DDB_ACTION_CTX_SELECTION],
        [NSString stringWithFormat:@"delete, context %d", DDB_ACTION_CTX_PLAYLIST],
        [NSString stringWithFormat:@"delete, context %d", DDB_ACTION_CTX_NOWPLAYING],
    ];
    XCTAssertEqualObjects(self.performer.calls, calls);
    XCTAssertEqualObjects([self valuesOf:self.performer.trackLists[0]], [self firstTracks:2 of:self.current]);
    XCTAssertEqualObjects([self valuesOf:self.performer.trackLists[1]], [self firstTracks:3 of:self.current]);
    XCTAssertEqualObjects([self valuesOf:self.performer.trackLists[2]], @[[NSValue valueWithPointer:_playingTrack]]);
}

#pragma mark - Media library and playback

- (void)test_refreshMediaLibrary {
    [self runAction:@"medialib_refresh" context:DDB_ACTION_CTX_MAIN];
    XCTAssertEqualObjects(self.performer.calls, @[@"refresh"]);
}

- (void)test_cycleRepeatMode_goesThroughAllModes {
    _repeatMode = DDB_REPEAT_ALL;
    NSMutableArray<NSNumber *> *modes = [NSMutableArray new];
    for (int i = 0; i < 3; i++) {
        [self runAction:@"loop_cycle" context:DDB_ACTION_CTX_MAIN];
        [modes addObject:@(_repeatMode)];
    }
    XCTAssertEqualObjects(modes, (@[@(DDB_REPEAT_SINGLE), @(DDB_REPEAT_OFF), @(DDB_REPEAT_ALL)]));
}

- (void)test_cycleShuffleMode_goesThroughAllModes {
    _shuffleMode = DDB_SHUFFLE_OFF;
    NSMutableArray<NSNumber *> *modes = [NSMutableArray new];
    for (int i = 0; i < 4; i++) {
        [self runAction:@"order_cycle" context:DDB_ACTION_CTX_MAIN];
        [modes addObject:@(_shuffleMode)];
    }
    XCTAssertEqualObjects(modes, (@[@(DDB_SHUFFLE_TRACKS), @(DDB_SHUFFLE_ALBUMS), @(DDB_SHUFFLE_RANDOM), @(DDB_SHUFFLE_OFF)]));
}

#pragma mark - The current playlist

- (void)test_playlistActions_getTheCurrentPlaylist {
    int refc = self.current->refc;
    [self runAction:@"crop_selected" context:DDB_ACTION_CTX_MAIN];
    [self runAction:@"remove_current_playlist" context:DDB_ACTION_CTX_MAIN];
    [self runAction:@"rename_current_playlist" context:DDB_ACTION_CTX_MAIN];
    XCTAssertEqualObjects(self.performer.calls, (@[@"crop Test", @"remove Test", @"rename Test"]));
    XCTAssertEqual(self.current->refc, refc);
}

- (void)test_playlistActions_noPerformer_releaseThePlaylist {
    CocoaUIActions.performer = nil;
    int refc = self.current->refc;
    [self runAction:@"remove_current_playlist" context:DDB_ACTION_CTX_MAIN];
    XCTAssertEqual(self.current->refc, refc);
}

#pragma mark - Windows

- (void)test_windowActions_showAndHide {
    for (NSString *name in @[@"show_player_window", @"hide_player_window", @"show_eq", @"hide_eq"]) {
        [self runAction:name context:DDB_ACTION_CTX_MAIN];
    }
    XCTAssertEqualObjects(self.performer.calls, (@[@"show main window", @"hide main window", @"show equalizer", @"hide equalizer"]));
}

@end
